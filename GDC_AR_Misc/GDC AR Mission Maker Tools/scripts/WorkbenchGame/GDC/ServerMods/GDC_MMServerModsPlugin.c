#ifdef WORKBENCH
//! Mission maker plugin writing the server config of the open mission: the group's template (GDC_MMServerModsConfig
//! m_sServerTemplate) with its "scenarioId" (the mission header pointing to the world) and its "mods" list filled, the
//! rest kept (settings of ACE, Coalition VON...). The list follows the rule of the GDC_MMServerModsConfig:
//! - the mission's own mods are the addons providing the resources it uses: its entities' prefabs and properties,
//!   followed through the files of the mission addon itself; the terrain is the addon of the parent world;
//! - a mod brought by another listed mod is not listed, except the dependencies of the mission's own mods, listed and
//!   pinned so that the server does not give them their latest version;
//! - versions are the ones loaded in the Workbench, read in each downloaded addon's ServerData.json. Reading the
//!   addons folder outside the Workbench file systems makes the Workbench ask for script authorization.
//! File name: [<lobby tag>-]<terrain>-<short mission name>.json, in _ServerConfigs next to the mission addon's folder,
//! under the world's path (GetMissionFolder).
//! Command line (tests): -wbModule=WorldEditor -plugin=GDC_MMServerModsPlugin -run -serverModsWorld="<world .ent>"
//! [-serverModsOutput=<folder>] [-serverModsAddonsDir=<downloaded addons folder>] [-serverModsShortName=<name>].
//! Each entry and warning is also written as a "[GDC_SERVERMODS]" log line.
[WorkbenchPluginAttribute(
	name: "Server Config",
	description: "Write the server config of the open mission: its mods and scenario in the group's template (rule in Plugins > Settings)",
	wbModules: { "WorldEditor" },
	category: "GDC",
	awesomeFontCode: 0xF03A)]
class GDC_MMServerModsPlugin : WorkbenchPlugin
{
	[Attribute("{3AA7B09B57BDBBDB}Configs/GDC MM/ServerMods.conf", desc: "Rule of the server configs. To change it, create a config inheriting GDC's in your GDC Mission Maker Local addon (Resource Browser > Create Inherited File), change what you need and select it here", params: "conf class=GDC_MMServerModsConfig")]
	protected ResourceName m_Config;

	protected static const string DEFAULT_CONFIG = "{3AA7B09B57BDBBDB}Configs/GDC MM/ServerMods.conf";
	protected static const string CAPTION = "Server Config";
	protected static const string LOG_PREFIX = "[Server Config] ";
	protected static const string DATA_PREFIX = "[GDC_SERVERMODS]";
	protected static const string MISSING = "?";
	protected static const ref array<string> EXPANDED_EXTENSIONS = { "et", "conf" };

	protected ref GDC_MMServerModsConfig m_Rule;
	protected bool m_bCommandLine;
	protected string m_sAddonsDirOverride;

	protected ref array<string> m_aLoaded;						//!< non-vanilla loaded addons, load order
	protected ref array<string> m_aVanillaIDs;					//!< IDs of the vanilla addons
	protected ref map<string, string> m_mProviders;				//!< resource path -> providing addon GUID, empty: vanilla, MISSING
	protected ref map<string, ref array<string>> m_mDependencies;	//!< addon GUID -> dependency GUIDs
	protected ref map<string, string> m_mAddonFolders;			//!< GUID -> downloaded addon folder
	protected ref array<string> m_aWarnings;
	protected ref array<string> m_aMissingResources;
	protected ref array<string> m_aFoundProjectFiles;

	//------------------------------------------------------------------------------------------------
	override void Configure()
	{
		Workbench.ScriptDialog(CAPTION + " - settings", "Rule of the server configs.", this);
	}

	//------------------------------------------------------------------------------------------------
	[ButtonAttribute("OK", true)]
	protected bool ButtonOK()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void Run()
	{
		WorldEditor worldEditor = Workbench.GetModule(WorldEditor);
		WorldEditorAPI api = worldEditor.GetApi();
		string worldPath;
		api.GetWorldPath(worldPath);
		if (worldPath.IsEmpty())
		{
			ShowError("open the mission world and save it first.");
			return;
		}

		GDC_MMServerModsDialog dialog = new GDC_MMServerModsDialog();
		dialog.m_sShortName = FilePath.StripExtension(FilePath.StripPath(worldPath));
		if (!Workbench.ScriptDialog(CAPTION, "Short mission name, used in the file name:\n[lobby]-<terrain>-<short name>.json", dialog))
			return;

		string summary = Generate(api, dialog.m_sShortName, string.Empty);
		if (!summary.IsEmpty())
			Workbench.Dialog(CAPTION, summary);
	}

	//------------------------------------------------------------------------------------------------
	override void RunCommandline()
	{
		m_bCommandLine = true;
		WorldEditor worldEditor = Workbench.GetModule(WorldEditor);
		string world, output, shortName;
		if (worldEditor)
		{
			worldEditor.GetCmdLine("-serverModsWorld", world);
			worldEditor.GetCmdLine("-serverModsOutput", output);
			worldEditor.GetCmdLine("-serverModsAddonsDir", m_sAddonsDirOverride);
			worldEditor.GetCmdLine("-serverModsShortName", shortName);
		}

		if (!worldEditor || world.IsEmpty() || !worldEditor.SetOpenedResource(world))
		{
			Print(DATA_PREFIX + " OPEN_FAILED|" + world, LogLevel.ERROR);
			Workbench.Exit(2);
			return;
		}

		if (shortName.IsEmpty())
			shortName = FilePath.StripExtension(FilePath.StripPath(world));

		string summary = Generate(worldEditor.GetApi(), shortName, output);
		Print(DATA_PREFIX + " DONE", LogLevel.NORMAL);
		if (summary.IsEmpty())
			Workbench.Exit(1);
		else
			Workbench.Exit(0);
	}

	//------------------------------------------------------------------------------------------------
	//! Builds and writes the server config.
	//! \param outputFolder folder receiving it, empty: the mission's own (GetMissionFolder); only tests give one
	//! \return summary shown to the mission maker, empty on failure (error already shown)
	protected string Generate(WorldEditorAPI api, string shortName, string outputFolder)
	{
		if (!LoadRule())
			return string.Empty;

		m_mProviders = new map<string, string>();
		m_mDependencies = new map<string, ref array<string>>();
		m_mAddonFolders = null;
		m_aWarnings = {};
		m_aMissingResources = {};
		ReadLoadedAddons();
		foreach (GDC_MMServerModsRefused refused : m_Rule.m_aRefused)
		{
			if (refused && m_aLoaded.Contains(refused.m_sModId))
			{
				ShowError(string.Format("the mission loads %1 (%2). %3", refused.m_sName, refused.m_sModId, refused.m_sReason));
				return string.Empty;
			}
		}

		string worldPath;
		api.GetWorldPath(worldPath);
		string missionAddon = GetAddonOfFileSystemPath(worldPath);
		if (missionAddon.IsEmpty())
		{
			ShowError("the addon of the mission world cannot be found: " + worldPath);
			return string.Empty;
		}

		int subScene = api.GetCurrentSubScene();
		array<IEntitySource> entities = {};
		for (int i = 0, count = api.GetEntityCount(subScene); i < count; i++)
		{
			IEntitySource source = api.GetEntity(subScene, i);
			if (source)
				entities.Insert(source);
		}

		// terrain: the addon of the parent world, none for a base game terrain
		ResourceName parentWorld = GetParentWorld(worldPath);
		string terrainName = FilePath.StripExtension(FilePath.StripPath(parentWorld.GetPath()));
		if (terrainName.IsEmpty())
			terrainName = "NoTerrain";

		string worldKey = terrainName;
		worldKey.ToLower();
		foreach (GDC_MMServerModsTerrainAlias alias : m_Rule.m_aTerrainAliases)
		{
			string aliasKey = alias.m_sWorld;
			aliasKey.ToLower();
			if (aliasKey == worldKey && !alias.m_sName.IsEmpty())
			{
				terrainName = alias.m_sName;
				break;
			}
		}

		string terrainAddon;
		if (!parentWorld.IsEmpty())
			terrainAddon = GetProvider(parentWorld.GetPath());

		if (terrainAddon == MISSING)
		{
			m_aWarnings.Insert("the addon of the terrain cannot be found: " + parentWorld.GetPath());
			terrainAddon = string.Empty;
		}

		GDC_MMServerModsLobby lobby = FindLobby(entities);
		set<string> used = CollectUsedAddons(entities, missionAddon);

		array<ref GDC_MMServerModsEntry> entries = BuildList(used, terrainAddon, missionAddon, lobby);
		string fileName = terrainName + "-" + shortName + ".json";
		if (lobby)
			fileName = lobby.m_sTag + "-" + fileName;

		string folder = outputFolder;
		if (folder.IsEmpty())
			folder = GetMissionFolder(worldPath, missionAddon);

		if (folder.IsEmpty())
		{
			ShowError("the mission addon is not a project on this computer: open the mission from its project to write its server config.");
			return string.Empty;
		}

		if (!CreateFolder(folder))
		{
			ShowError("the folder of the server config cannot be created: " + folder);
			return string.Empty;
		}

		folder.Replace("\\", "/");
		if (!folder.EndsWith("/"))
			folder += "/";

		string template = ReadText(m_Rule.m_sServerTemplate);
		if (template.IsEmpty())
		{
			ShowError("the server config template cannot be read: " + m_Rule.m_sServerTemplate + ".");
			return string.Empty;
		}

		string content = FillTemplate(template, FindScenario(worldPath, missionAddon), entries);
		if (content.IsEmpty())
		{
			ShowError("the server config template has no \"scenarioId\" or no \"mods\" list: " + m_Rule.m_sServerTemplate + ".");
			return string.Empty;
		}

		string file = folder + fileName;
		array<string> changes = CompareWithExisting(file, entries);
		if (!WriteText(file, content))
		{
			ShowError("the file cannot be written: " + file);
			return string.Empty;
		}

		return Report(file, entries, changes);
	}

	//------------------------------------------------------------------------------------------------
	protected bool LoadRule()
	{
		ResourceName config = m_Config;
		if (config.IsEmpty())
			config = DEFAULT_CONFIG;

		Resource resource = Resource.Load(config);
		if (resource && resource.IsValid())
			m_Rule = GDC_MMServerModsConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(resource.GetResource().ToBaseContainer()));

		if (!m_Rule)
		{
			ShowError("the rule config cannot be loaded (GDC_MMServerModsConfig): " + config.GetPath() + ".\n\nSelect one in Plugins > Settings > " + CAPTION + ".");
			return false;
		}

		if (!m_Rule.m_aBase)
			m_Rule.m_aBase = {};

		if (!m_Rule.m_aLobbies)
			m_Rule.m_aLobbies = {};

		if (!m_Rule.m_aNeverPinned)
			m_Rule.m_aNeverPinned = {};

		if (!m_Rule.m_aExcluded)
			m_Rule.m_aExcluded = {};

		if (!m_Rule.m_aRefused)
			m_Rule.m_aRefused = {};

		if (!m_Rule.m_aLoadAfter)
			m_Rule.m_aLoadAfter = {};

		if (!m_Rule.m_aTerrainAliases)
			m_Rule.m_aTerrainAliases = {};

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void ReadLoadedAddons()
	{
		m_aLoaded = {};
		m_aVanillaIDs = {};
		array<string> guids = {};
		GameProject.GetLoadedAddons(guids);
		foreach (string guid : guids)
		{
			if (GameProject.IsVanillaAddon(guid))
				m_aVanillaIDs.Insert(GameProject.GetAddonID(guid));
			else
				m_aLoaded.Insert(guid);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return GUID of the loaded addon of a "$<addon ID>:path" path, empty when none
	protected string GetAddonOfFileSystemPath(string path)
	{
		int colon = path.IndexOf(":");
		if (!path.StartsWith("$") || colon < 2)
			return string.Empty;

		string id = path.Substring(1, colon - 1);
		foreach (string guid : m_aLoaded)
		{
			if (GameProject.GetAddonID(guid) == id)
				return guid;
		}

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! \return GUID of the addon defining the file: empty when the base game has it, else the first loaded addon
	//! holding it (an addon loads after its dependencies), MISSING when none
	protected string GetProvider(string path)
	{
		path.Replace("\\", "/");
		string provider;
		if (m_mProviders.Find(path, provider))
			return provider;

		provider = MISSING;
		foreach (string id : m_aVanillaIDs)
		{
			if (FileIO.FileExists("$" + id + ":" + path))
			{
				provider = string.Empty;
				break;
			}
		}

		if (provider == MISSING)
		{
			foreach (string guid : m_aLoaded)
			{
				if (FileIO.FileExists("$" + GameProject.GetAddonID(guid) + ":" + path))
				{
					provider = guid;
					break;
				}
			}
		}

		m_mProviders.Insert(path, provider);
		return provider;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the first lobby whose game mode class an entity of the mission inherits, null when none
	protected GDC_MMServerModsLobby FindLobby(notnull array<IEntitySource> entities)
	{
		foreach (GDC_MMServerModsLobby lobby : m_Rule.m_aLobbies)
		{
			typename base = lobby.m_sGameModeClass.ToType();
			foreach (IEntitySource entity : entities)
			{
				string className = entity.GetClassName();
				if (className == lobby.m_sGameModeClass)
					return lobby;

				typename type = className.ToType();
				if (base && type && type.IsInherited(base))
					return lobby;
			}
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return addons providing the resources the mission uses, the mission addon's own files followed
	protected set<string> CollectUsedAddons(notnull array<IEntitySource> entities, string missionAddon)
	{
		array<ResourceName> queue = {};
		set<string> seen = new set<string>();
		foreach (IEntitySource entity : entities)
		{
			AddResource(queue, seen, SCR_BaseContainerTools.GetPrefabResourceName(entity));
			CollectContainer(entity, queue, seen);
		}

		set<string> used = new set<string>();
		for (int i = 0; i < queue.Count(); i++)
		{
			ResourceName resource = queue[i];
			string path = resource.GetPath();
			string provider = GetProvider(path);
			if (provider == MISSING)
			{
				m_aMissingResources.Insert(resource);
				continue;
			}

			if (provider.IsEmpty())
				continue;

			used.Insert(provider);
			string extension;
			FilePath.StripExtension(path, extension);
			extension.ToLower();
			if (provider != missionAddon || !EXPANDED_EXTENSIONS.Contains(extension))
				continue;

			// a file of the mission addon: what it uses is needed too
			Resource loaded = Resource.Load(resource);
			if (!loaded || !loaded.IsValid())
				continue;

			BaseContainer container = loaded.GetResource().ToBaseContainer();
			if (!container)
				continue;

			BaseContainer ancestor = container.GetAncestor();
			if (ancestor)
				AddResource(queue, seen, ancestor.GetResourceName());

			CollectContainer(container, queue, seen);
		}

		return used;
	}

	//------------------------------------------------------------------------------------------------
	//! Every resource referenced by the values a container sets itself, in its components and the objects it holds.
	//! Inherited values are left out: they belong to the prefab's addon, listed through the prefab
	protected static void CollectContainer(BaseContainer container, notnull array<ResourceName> queue, notnull set<string> seen)
	{
		CollectValues(container, queue, seen);

		IEntitySource source = container.ToEntitySource();
		if (!source)
			return;

		for (int i = 0, count = source.GetComponentCount(); i < count; i++)
		{
			CollectValues(source.GetComponent(i), queue, seen);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void CollectValues(BaseContainer container, notnull array<ResourceName> queue, notnull set<string> seen)
	{
		for (int i = 0, count = container.GetNumVars(); i < count; i++)
		{
			string name = container.GetVarName(i);
			if (!container.IsVariableSetDirectly(name))
				continue;

			DataVarType type = container.GetDataVarType(i);
			if (type == DataVarType.RESOURCE_NAME)
			{
				ResourceName single;
				container.Get(name, single);
				AddResource(queue, seen, single);
			}
			else if (type == DataVarType.RESOURCE_NAME_ARRAY)
			{
				array<ResourceName> resources = {};
				container.Get(name, resources);
				foreach (ResourceName listed : resources)
				{
					AddResource(queue, seen, listed);
				}
			}
			else if (type == DataVarType.OBJECT)
			{
				BaseContainer child = container.GetObject(name);
				if (child)
					CollectValues(child, queue, seen);
			}
			else if (type == DataVarType.OBJECT_ARRAY && name != "components")
			{
				BaseContainerList children = container.GetObjectArray(name);
				if (!children)
					continue;

				for (int c = 0, childCount = children.Count(); c < childCount; c++)
				{
					BaseContainer element = children.Get(c);
					if (element)
						CollectValues(element, queue, seen);
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void AddResource(notnull array<ResourceName> queue, notnull set<string> seen, ResourceName resource)
	{
		if (resource.IsEmpty() || resource.GetPath().IsEmpty() || seen.Contains(resource))
			return;

		seen.Insert(resource);
		queue.Insert(resource);
	}

	//------------------------------------------------------------------------------------------------
	//! The list, by the rule: terrain, mission mods (each after its pinned dependencies), base mods with the lobby
	//! mods inserted, mission addon
	protected array<ref GDC_MMServerModsEntry> BuildList(notnull set<string> used, string terrainAddon, string missionAddon, GDC_MMServerModsLobby lobby)
	{
		// what the base and the lobby bring is never listed as a mission mod
		array<string> fixedMods = {};
		foreach (GDC_MMServerMod baseMod : m_Rule.m_aBase)
		{
			fixedMods.Insert(baseMod.m_sModId);
			if (!m_aLoaded.Contains(baseMod.m_sModId))
				m_aWarnings.Insert(baseMod.m_sName + " (base mod) is not loaded: what it brings cannot be known");
		}

		if (lobby)
		{
			foreach (GDC_MMServerMod pinnedMod : lobby.m_aPinned)
			{
				fixedMods.Insert(pinnedMod.m_sModId);
			}

			foreach (GDC_MMServerMod unpinnedMod : lobby.m_aUnpinned)
			{
				fixedMods.Insert(unpinnedMod.m_sModId);
			}
		}

		set<string> fixedClosure = GetClosure(fixedMods);
		set<string> excluded = GetIds(m_Rule.m_aExcluded);

		// mission mods, load order, then those another one brings dropped (the terrain is always listed)
		array<string> candidates = {};
		foreach (string loaded : m_aLoaded)
		{
			if ((used.Contains(loaded) || loaded == terrainAddon) && loaded != missionAddon && !fixedClosure.Contains(loaded) && !excluded.Contains(loaded))
				candidates.Insert(loaded);
		}

		array<string> topLevel = {};
		foreach (string candidate : candidates)
		{
			bool brought;
			foreach (string other : candidates)
			{
				if (other != candidate && GetClosureOf(other).Contains(candidate))
				{
					brought = true;
					break;
				}
			}

			if (!brought || candidate == terrainAddon)
				topLevel.Insert(candidate);
		}

		if (!terrainAddon.IsEmpty() && topLevel.Contains(terrainAddon))
		{
			topLevel.RemoveItemOrdered(terrainAddon);
			topLevel.InsertAt(terrainAddon, 0);
		}

		array<ref GDC_MMServerModsEntry> entries = {};
		set<string> listed = new set<string>();
		foreach (string guid : topLevel)
		{
			if (m_Rule.m_bPinMissionMods && m_Rule.m_bPinDependencies)
			{
				set<string> closure = GetClosureOf(guid);
				foreach (string dependency : m_aLoaded)
				{
					if (dependency != guid && closure.Contains(dependency) && !listed.Contains(dependency) && !fixedClosure.Contains(dependency) && !excluded.Contains(dependency))
						AddEntry(entries, listed, dependency, string.Empty, true, "dependency of " + GameProject.GetAddonTitle(guid));
				}
			}

			string reason = "used by the mission";
			if (guid == terrainAddon)
				reason = "terrain";

			AddEntry(entries, listed, guid, string.Empty, m_Rule.m_bPinMissionMods, reason);
		}

		CheckLoadAfter(entries, fixedClosure);

		foreach (int b, GDC_MMServerMod listedBase : m_Rule.m_aBase)
		{
			if (b == m_Rule.m_iLobbyAfterBase && lobby)
				AddLobby(entries, listed, lobby);

			AddEntry(entries, listed, listedBase.m_sModId, listedBase.m_sName, false, "base");
		}

		if (lobby && m_Rule.m_iLobbyAfterBase >= m_Rule.m_aBase.Count())
			AddLobby(entries, listed, lobby);

		AddEntry(entries, listed, missionAddon, string.Empty, false, "mission addon");
		return entries;
	}

	//------------------------------------------------------------------------------------------------
	protected void AddLobby(notnull array<ref GDC_MMServerModsEntry> entries, notnull set<string> listed, notnull GDC_MMServerModsLobby lobby)
	{
		foreach (GDC_MMServerMod pinned : lobby.m_aPinned)
		{
			AddEntry(entries, listed, pinned.m_sModId, pinned.m_sName, true, "lobby");
		}

		foreach (GDC_MMServerMod unpinned : lobby.m_aUnpinned)
		{
			AddEntry(entries, listed, unpinned.m_sModId, unpinned.m_sName, false, "lobby");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void AddEntry(notnull array<ref GDC_MMServerModsEntry> entries, notnull set<string> listed, string guid, string name, bool pin, string reason)
	{
		if (listed.Contains(guid))
			return;

		listed.Insert(guid);
		GDC_MMServerModsEntry entry = new GDC_MMServerModsEntry();
		entry.m_sModId = guid;
		entry.m_sName = name;
		if (entry.m_sName.IsEmpty())
			entry.m_sName = GameProject.GetAddonTitle(guid);

		if (entry.m_sName.IsEmpty())
			entry.m_sName = guid;

		entry.m_sReason = reason;
		if (pin && !GetIds(m_Rule.m_aNeverPinned).Contains(guid))
		{
			entry.m_sVersion = GetVersion(guid);
			if (entry.m_sVersion.IsEmpty())
				m_aWarnings.Insert(entry.m_sName + ": no published version found in the Workbench addons (local project?), listed without a version");
		}

		entries.Insert(entry);
	}

	//------------------------------------------------------------------------------------------------
	//! Warns when a mission mod, listed before the base mods, brings a mod that must load after m_LoadBefore
	protected void CheckLoadAfter(notnull array<ref GDC_MMServerModsEntry> missionEntries, notnull set<string> fixedClosure)
	{
		if (!m_Rule.m_LoadBefore || !fixedClosure.Contains(m_Rule.m_LoadBefore.m_sModId))
			return;

		foreach (GDC_MMServerModsEntry entry : missionEntries)
		{
			set<string> closure = GetClosureOf(entry.m_sModId);
			foreach (GDC_MMServerMod after : m_Rule.m_aLoadAfter)
			{
				if (closure.Contains(after.m_sModId))
					m_aWarnings.Insert(entry.m_sName + " brings " + after.m_sName + ", which then loads before " + m_Rule.m_LoadBefore.m_sName + ": tell the group's admins");
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static set<string> GetIds(notnull array<ref GDC_MMServerMod> mods)
	{
		set<string> ids = new set<string>();
		foreach (GDC_MMServerMod mod : mods)
		{
			ids.Insert(mod.m_sModId);
		}

		return ids;
	}

	//------------------------------------------------------------------------------------------------
	protected set<string> GetClosureOf(string guid)
	{
		array<string> guids = {};
		guids.Insert(guid);
		return GetClosure(guids);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the addons and all their dependencies, recursively (vanilla excluded)
	protected set<string> GetClosure(notnull array<string> guids)
	{
		set<string> closure = new set<string>();
		array<string> stack = {};
		stack.Copy(guids);
		while (!stack.IsEmpty())
		{
			string guid = stack[stack.Count() - 1];
			stack.Remove(stack.Count() - 1);
			if (closure.Contains(guid) || GameProject.IsVanillaAddon(guid))
				continue;

			closure.Insert(guid);
			foreach (string dependency : GetDependencies(guid))
			{
				stack.Insert(dependency);
			}
		}

		return closure;
	}

	//------------------------------------------------------------------------------------------------
	//! \return dependency GUIDs listed in the addon's addon.gproj (the local project's, else the downloaded addon's)
	protected array<string> GetDependencies(string guid)
	{
		array<string> dependencies = m_mDependencies.Get(guid);
		if (dependencies)
			return dependencies;

		dependencies = {};
		m_mDependencies.Insert(guid, dependencies);

		// the local project's folder, else the downloaded addon's
		string folder;
		if (!Workbench.GetAbsolutePath("$" + GameProject.GetAddonID(guid) + ":", folder, true))
			folder = GetAddonFolder(guid);

		if (folder.IsEmpty())
			return dependencies;

		string gproj = FindProjectFile(folder);
		if (gproj.IsEmpty())
		{
			m_aWarnings.Insert(GameProject.GetAddonTitle(guid) + ": no .gproj file in " + folder + ", its dependencies are unknown");
			return dependencies;
		}

		string text = ReadText(gproj);
		int start = text.IndexOf("Dependencies");
		if (start < 0)
			return dependencies;

		int open = text.IndexOfFrom(start, "{");
		int close = text.IndexOfFrom(start, "}");
		if (open < 0 || close < open)
			return dependencies;

		array<string> parts = {};
		text.Substring(open + 1, close - open - 1).Split("\"", parts, true);
		foreach (string part : parts)
		{
			part.TrimInPlace();
			if (part.Length() == 16)
				dependencies.Insert(part);
		}

		return dependencies;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the project file at the root of an addon folder: addon.gproj, else any .gproj (ACE ships dev.gproj)
	protected string FindProjectFile(string folder)
	{
		folder.Replace("\\", "/");
		if (!folder.EndsWith("/"))
			folder += "/";

		if (FileIO.FileExists(folder + "addon.gproj"))
			return folder + "addon.gproj";

		m_aFoundProjectFiles = {};
		FileIO.FindFiles(OnProjectFile, folder, ".gproj");
		foreach (string file : m_aFoundProjectFiles)
		{
			file.Replace("\\", "/");
			if (FilePath.StripPath(file).Length() + folder.Length() == file.Length())
				return file;
		}

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnProjectFile(string fileName, FileAttribute attributes = 0, string filesystem = string.Empty)
	{
		m_aFoundProjectFiles.Insert(fileName);
	}

	//------------------------------------------------------------------------------------------------
	//! \return version of the downloaded addon (its ServerData.json revision), empty when not found
	protected string GetVersion(string guid)
	{
		string folder = GetAddonFolder(guid);
		if (folder.IsEmpty())
			return string.Empty;

		string text = ReadText(folder + "/ServerData.json");
		int revision = text.IndexOf("\"revision\"");
		if (revision < 0)
			return string.Empty;

		int key = text.IndexOfFrom(revision, "\"version\"");
		if (key < 0)
			return string.Empty;

		int colon = text.IndexOfFrom(key + 9, ":");
		int open = text.IndexOfFrom(colon, "\"");
		int close = text.IndexOfFrom(open + 1, "\"");
		if (colon < 0 || open < 0 || close < 0)
			return string.Empty;

		return text.Substring(open + 1, close - open - 1);
	}

	//------------------------------------------------------------------------------------------------
	//! \return folder of a downloaded addon (<name>_<GUID>), empty when not found. The Workbench's addons folder is
	//! looked for first, then the game's
	protected string GetAddonFolder(string guid)
	{
		if (!m_mAddonFolders)
		{
			m_mAddonFolders = new map<string, string>();
			foreach (string root : GetAddonRoots())
			{
				FileIO.FindFiles(OnAddonFile, root, string.Empty);
			}
		}

		return m_mAddonFolders.Get(guid);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnAddonFile(string fileName, FileAttribute attributes = 0, string filesystem = string.Empty)
	{
		if (!(attributes & FileAttribute.DIRECTORY))
			return;

		fileName.Replace("\\", "/");
		string folderName = FilePath.StripPath(fileName);
		int underscore = folderName.LastIndexOf("_");
		if (underscore < 0 || folderName.Length() - underscore - 1 != 16)
			return;

		string guid = folderName.Substring(underscore + 1, 16);
		if (!m_mAddonFolders.Contains(guid))
			m_mAddonFolders.Insert(guid, fileName);
	}

	//------------------------------------------------------------------------------------------------
	//! \return folders of downloaded addons: the command line one, the profile's sibling "addons", the Workbench's, the game's
	protected array<string> GetAddonRoots()
	{
		array<string> roots = {};
		if (!m_sAddonsDirOverride.IsEmpty())
			roots.Insert(m_sAddonsDirOverride);

		string profile;
		if (!Workbench.GetAbsolutePath("$profile:", profile, true))
			return roots;

		profile.Replace("\\", "/");
		string profileParent = GetParentFolder(profile);
		string myGames = GetParentFolder(profileParent);
		array<string> candidates = {};
		candidates.Insert(profileParent + "/addons");
		candidates.Insert(myGames + "/ArmaReforgerWorkbench/addons");
		candidates.Insert(myGames + "/ArmaReforger/addons");
		foreach (string candidate : candidates)
		{
			if (!roots.Contains(candidate) && FileIO.FileExists(candidate))
				roots.Insert(candidate);
		}

		return roots;
	}

	//------------------------------------------------------------------------------------------------
	//! \return parent of a folder, without the trailing slash
	protected static string GetParentFolder(string folder)
	{
		while (folder.EndsWith("/"))
		{
			folder = folder.Substring(0, folder.Length() - 1);
		}

		int slash = folder.LastIndexOf("/");
		if (slash <= 0)
			return folder;

		return folder.Substring(0, slash);
	}

	//------------------------------------------------------------------------------------------------
	protected static string ReadText(string path)
	{
		FileHandle file = FileIO.OpenFile(path, FileMode.READ);
		if (!file)
			return string.Empty;

		string text, line;
		while (file.ReadLine(line) >= 0)
		{
			line.Replace("\r", string.Empty);
			text += line + "\n";
		}

		file.Close();
		return text;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the parent world of the mission world, empty when none
	protected static ResourceName GetParentWorld(string worldPath)
	{
		string absolute;
		if (!Workbench.GetAbsolutePath(worldPath, absolute, true))
			absolute = worldPath;

		FileHandle file = FileIO.OpenFile(absolute, FileMode.READ);
		if (!file)
			return ResourceName.Empty;

		string line;
		ResourceName parent;
		while (file.ReadLine(line) >= 0)
		{
			line.TrimInPlace();
			if (!line.StartsWith("Parent "))
				continue;

			int start = line.IndexOf("\"");
			int end = line.LastIndexOf("\"");
			if (start >= 0 && end > start)
				parent = line.Substring(start + 1, end - start - 1);

			break;
		}

		file.Close();
		return parent;
	}

	//------------------------------------------------------------------------------------------------
	//! \return folder of the mission's server config: _ServerConfigs next to the mission addon's folder (outside it, so
	//! never published with it), then the world's path under worlds/. Empty when the addon is not a local project
	//! e.g. <repo>/GDC_AR_Missions/_ServerConfigs/tanin69/Ca Flume/ for GDC_Missions/worlds/tanin69/Ca Flume/Ca_Flume.ent
	protected static string GetMissionFolder(string worldPath, string missionAddon)
	{
		string addonRoot = "$" + GameProject.GetAddonID(missionAddon) + ":";
		string addonFolder;
		if (!Workbench.GetAbsolutePath(addonRoot, addonFolder, true))
			return string.Empty;

		addonFolder.Replace("\\", "/");
		string worldFolder = FilePath.StripFileName(worldPath.Substring(addonRoot.Length(), worldPath.Length() - addonRoot.Length()));
		worldFolder.Replace("\\", "/");
		string lower = worldFolder;
		lower.ToLower();
		if (lower.StartsWith("worlds/"))
			worldFolder = worldFolder.Substring(7, worldFolder.Length() - 7);

		return GetParentFolder(addonFolder) + "/_ServerConfigs/" + worldFolder;
	}

	//------------------------------------------------------------------------------------------------
	//! Creates the folder and its missing parents.
	//! \return whether the folder exists
	protected static bool CreateFolder(string folder)
	{
		folder.Replace("\\", "/");
		array<string> parts = {};
		folder.Split("/", parts, false);
		string path;
		foreach (int i, string part : parts)
		{
			if (i > 0)
				path += "/";

			path += part;
			if (part.IsEmpty() || part.EndsWith(":") || FileIO.FileExists(path))
				continue;

			FileIO.MakeDirectory(path);
		}

		return FileIO.FileExists(folder);
	}

	//------------------------------------------------------------------------------------------------
	//! \return changes from the existing file of that name, empty when there is none
	protected static array<string> CompareWithExisting(string file, notnull array<ref GDC_MMServerModsEntry> entries)
	{
		array<string> changes = {};
		if (!FileIO.FileExists(file))
			return changes;

		// "modId" then optional "version" lines of each entry, as this plugin and the repo's lists write them
		map<string, string> before = new map<string, string>();
		array<string> lines = {};
		ReadText(file).Split("\n", lines, true);
		string current;
		foreach (string line : lines)
		{
			string key, value;
			if (!ReadJsonPair(line, key, value))
				continue;

			if (key == "modId")
			{
				current = value;
				before.Insert(current, string.Empty);
			}
			else if (key == "version" && !current.IsEmpty())
			{
				before.Set(current, value);
			}
		}

		set<string> now = new set<string>();
		foreach (GDC_MMServerModsEntry entry : entries)
		{
			now.Insert(entry.m_sModId);
			string oldVersion;
			if (!before.Find(entry.m_sModId, oldVersion))
				changes.Insert("+ " + entry.m_sName);
			else if (oldVersion != entry.m_sVersion)
				changes.Insert("~ " + entry.m_sName + ": " + DescribeVersion(oldVersion) + " -> " + DescribeVersion(entry.m_sVersion));
		}

		foreach (string removed, string removedVersion : before)
		{
			if (!now.Contains(removed))
				changes.Insert("- " + removed);
		}

		if (changes.IsEmpty())
			changes.Insert("= same mods and versions as before");

		return changes;
	}

	//------------------------------------------------------------------------------------------------
	protected static string DescribeVersion(string version)
	{
		if (version.IsEmpty())
			return "latest";

		return version;
	}

	//------------------------------------------------------------------------------------------------
	//! Reads a "key": "value" line
	protected static bool ReadJsonPair(string line, out string key, out string value)
	{
		array<string> parts = {};
		line.Split("\"", parts, false);
		if (parts.Count() < 5)
			return false;

		key = parts[1];
		value = parts[3];
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the template with its "scenarioId" value and its "mods" list replaced, the rest kept as written; empty
	//! when the template has either missing
	protected string FillTemplate(string template, string scenario, notnull array<ref GDC_MMServerModsEntry> entries)
	{
		// "scenarioId": "<value>"
		int key = template.IndexOf("\"scenarioId\"");
		if (key < 0)
			return string.Empty;

		int colon = template.IndexOfFrom(key + 12, ":");
		int open = template.IndexOfFrom(colon, "\"");
		int close = template.IndexOfFrom(open + 1, "\"");
		if (colon < 0 || open < 0 || close < 0)
			return string.Empty;

		if (scenario.IsEmpty())
			scenario = template.Substring(open + 1, close - open - 1);

		template = template.Substring(0, open + 1) + scenario + template.Substring(close, template.Length() - close);

		// "mods": [ ... ], replaced whole, indented like its key
		key = template.IndexOf("\"mods\"");
		if (key < 0)
			return string.Empty;

		open = template.IndexOfFrom(key, "[");
		if (open < 0)
			return string.Empty;

		int depth;
		close = -1;
		for (int i = open, length = template.Length(); i < length; i++)
		{
			string character = template.Get(i);
			if (character == "[")
				depth++;
			else if (character == "]")
				depth--;

			if (depth == 0)
			{
				close = i;
				break;
			}
		}

		if (close < 0)
			return string.Empty;

		int lineStart = template.Substring(0, key).LastIndexOf("\n") + 1;
		string indent = template.Substring(lineStart, key - lineStart);
		string mods = "[";
		foreach (int e, GDC_MMServerModsEntry entry : entries)
		{
			mods += "\n" + indent + "    {";
			mods += "\n" + indent + "        \"modId\": \"" + entry.m_sModId + "\",";
			mods += "\n" + indent + "        \"name\": \"" + EscapeJson(entry.m_sName) + "\"";
			if (!entry.m_sVersion.IsEmpty())
				mods += ",\n" + indent + "        \"version\": \"" + EscapeJson(entry.m_sVersion) + "\"";

			mods += "\n" + indent + "    }";
			if (e < entries.Count() - 1)
				mods += ",";
		}

		mods += "\n" + indent + "]";
		return template.Substring(0, open) + mods + template.Substring(close + 1, template.Length() - close - 1);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the mission header of the world (a .conf of the mission addon whose World is the world), its
	//! resource name; empty when none, with a warning
	protected string FindScenario(string worldPath, string missionAddon)
	{
		string addonRoot = "$" + GameProject.GetAddonID(missionAddon) + ":";
		string worldFile = worldPath.Substring(addonRoot.Length(), worldPath.Length() - addonRoot.Length());

		// a header keeps the world's GUID with the path it had then: a moved world is matched by its GUID
		string worldKey = worldFile;
		string worldResource = Workbench.GetResourceName(worldFile);
		int guidEnd = worldResource.IndexOf("}");
		if (worldResource.StartsWith("{") && guidEnd > 0)
			worldKey = worldResource.Substring(0, guidEnd + 1);

		array<string> found = {};
		foreach (ResourceName conf : SCR_WorkbenchHelper.SearchWorkbenchResources({ "conf" }, null, addonRoot))
		{
			string text = ReadText(addonRoot + conf.GetPath());
			int world = text.IndexOf("World \"");
			if (world < 0)
				continue;

			int lineEnd = text.IndexOfFrom(world, "\n");
			if (lineEnd < 0)
				lineEnd = text.Length();

			if (text.Substring(world, lineEnd - world).Contains(worldKey))
				found.Insert(conf);
		}

		if (found.IsEmpty())
		{
			m_aWarnings.Insert("no mission header (.conf) points to this world: \"scenarioId\" left as in the template");
			return string.Empty;
		}

		if (found.Count() > 1)
			m_aWarnings.Insert(found.Count().ToString() + " mission headers point to this world, the first one is used: " + found[0]);

		return found[0];
	}

	//------------------------------------------------------------------------------------------------
	protected static bool WriteText(string path, string text)
	{
		FileHandle file = FileIO.OpenFile(path, FileMode.WRITE);
		if (!file)
			return false;

		array<string> lines = {};
		text.Split("\n", lines, false);
		if (!lines.IsEmpty() && lines[lines.Count() - 1].IsEmpty())
			lines.Remove(lines.Count() - 1);

		foreach (string line : lines)
		{
			file.WriteLine(line);
		}

		file.Close();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static string EscapeJson(string text)
	{
		text.Replace("\\", "\\\\");
		text.Replace("\"", "\\\"");
		return text;
	}

	//------------------------------------------------------------------------------------------------
	protected string Report(string file, notnull array<ref GDC_MMServerModsEntry> entries, notnull array<string> changes)
	{
		if (!m_aMissingResources.IsEmpty())
		{
			string examples;
			int count = m_aMissingResources.Count();
			if (count > 3)
				count = 3;

			for (int i = 0; i < count; i++)
			{
				examples += "\n  " + m_aMissingResources[i];
			}

			m_aWarnings.Insert(m_aMissingResources.Count().ToString() + " resource(s) found in no loaded addon (run Check Mission):" + examples);
		}

		string summary = "Server config written: " + file + "\n";
		Print(LOG_PREFIX + "server config written: " + file, LogLevel.NORMAL);
		Print(DATA_PREFIX + " FILE|" + file, LogLevel.NORMAL);
		foreach (GDC_MMServerModsEntry entry : entries)
		{
			string line = entry.m_sName;
			if (!entry.m_sVersion.IsEmpty())
				line += " " + entry.m_sVersion;

			summary += "\n" + line + "  (" + entry.m_sReason + ")";
			Print(LOG_PREFIX + line + " (" + entry.m_sReason + ", " + entry.m_sModId + ")", LogLevel.NORMAL);
			Print(DATA_PREFIX + " ENTRY|" + entry.m_sModId + "|" + entry.m_sName + "|" + entry.m_sVersion + "|" + entry.m_sReason, LogLevel.NORMAL);
		}

		summary += "\n\nChanges from the previous file:";
		foreach (string change : changes)
		{
			summary += "\n" + change;
			Print(LOG_PREFIX + change, LogLevel.NORMAL);
		}

		if (!m_aWarnings.IsEmpty())
		{
			summary += "\n\nWarnings:";
			foreach (string warning : m_aWarnings)
			{
				summary += "\n- " + warning;
				Print(LOG_PREFIX + warning, LogLevel.WARNING);
				Print(DATA_PREFIX + " WARN|" + warning, LogLevel.NORMAL);
			}
		}

		return summary;
	}

	//------------------------------------------------------------------------------------------------
	protected void ShowError(string message)
	{
		Print(LOG_PREFIX + message, LogLevel.ERROR);
		Print(DATA_PREFIX + " ERROR|" + message, LogLevel.NORMAL);
		if (!m_bCommandLine)
			Workbench.Dialog(CAPTION, "Cannot write the server config: " + message);
	}
}

//------------------------------------------------------------------------------------------------
class GDC_MMServerModsEntry
{
	string m_sModId;
	string m_sName;
	string m_sVersion;	//!< empty: not pinned
	string m_sReason;	//!< why it is listed, shown to the mission maker
}

//------------------------------------------------------------------------------------------------
//! Question asked at each run
class GDC_MMServerModsDialog
{
	[Attribute(desc: "Short mission name in the file name, the world file name by default")]
	string m_sShortName;

	//------------------------------------------------------------------------------------------------
	[ButtonAttribute("Write", true)]
	protected int ButtonWrite()
	{
		return 1;
	}

	//------------------------------------------------------------------------------------------------
	[ButtonAttribute("Cancel")]
	protected int ButtonCancel()
	{
		return 0;
	}
}
#endif
