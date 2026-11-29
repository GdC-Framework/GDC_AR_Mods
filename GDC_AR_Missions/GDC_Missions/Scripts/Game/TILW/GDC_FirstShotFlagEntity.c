[EntityEditorProps(category: "GameScripted/GDC", description: "Sets a TILW flag at the first shot fired within a radius")]
class GDC_FirstShotFlagEntityClass : GenericEntityClass
{
}

//! Ammo state of one weapon manager (character or turret) at the last poll.
class GDC_FirstShotSample
{
	BaseWeaponManagerComponent m_WeaponManager;
	BaseMagazineComponent m_Magazine;
	int m_iAmmo;
}

//! Sets a TILW mission flag once, at the first shot fired by anyone (player or AI, on foot or in a turret)
//! standing within m_fRadius of this entity. Server only, lobby-neutral.
//!
//! A shot is detected by the ammo it uses: the magazine of the current weapon is the same as at the last
//! poll and holds fewer rounds. A reload changes the magazine, so it never counts.
//! Why not an event: on a dedicated server none is raised for AI shots. The character's "OnProjectileShot"
//! is players only, and SCR_MuzzleEffectComponent.OnFired only runs on machines that render the shot
//! (it works in Workbench, not on a dedicated server). To replace by an event when the game offers one.
//! Not detected: launchers and grenades (the round is the magazine, it leaves with the shot).
class GDC_FirstShotFlagEntity : GenericEntity
{
	[Attribute("", desc: "TILW flag set at the first shot")]
	protected string m_sFlagName;

	[Attribute("250", params: "1 inf", desc: "Radius around this entity in which a shot counts [m]")]
	protected float m_fRadius;

	[Attribute("2", params: "1 inf", desc: "How often the shooters inside the radius are listed [s]")]
	protected float m_fScanPeriod;

	[Attribute("0.5", params: "0.1 inf", desc: "How often their ammo is read [s]")]
	protected float m_fPollPeriod;

	protected ref array<ref GDC_FirstShotSample> m_aSamples = {};
	protected ref array<IEntity> m_aFound = {};
	protected bool m_bDone;

	//------------------------------------------------------------------------------------------------
	void GDC_FirstShotFlagEntity(IEntitySource src, IEntity parent)
	{
		SetEventMask(EntityEvent.INIT);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		if (!GetGame().InPlayMode() || !Replication.IsServer())
			return;

		if (m_sFlagName.IsEmpty())
		{
			Print(string.Format("GDC_FirstShotFlagEntity %1: no flag name, disabled.", GetName()), LogLevel.ERROR);
			return;
		}

		GetGame().GetCallqueue().CallLater(Scan, m_fScanPeriod * 1000, true);
		GetGame().GetCallqueue().CallLater(Poll, m_fPollPeriod * 1000, true);
	}

	//------------------------------------------------------------------------------------------------
	void ~GDC_FirstShotFlagEntity()
	{
		Stop();
	}

	//------------------------------------------------------------------------------------------------
	//! Lists the weapon managers (characters, turrets) inside the radius; the ones that left it are dropped.
	protected void Scan()
	{
		m_aFound.Clear();
		GetWorld().QueryEntitiesBySphere(GetOrigin(), m_fRadius, AddShooter, null, EQueryEntitiesFlags.DYNAMIC);

		array<ref GDC_FirstShotSample> samples = {};
		foreach (IEntity entity : m_aFound)
		{
			BaseWeaponManagerComponent weaponManager = BaseWeaponManagerComponent.Cast(entity.FindComponent(BaseWeaponManagerComponent));
			GDC_FirstShotSample sample = FindSample(weaponManager);
			if (!sample)
			{
				sample = new GDC_FirstShotSample();
				sample.m_WeaponManager = weaponManager;
				ReadAmmo(weaponManager, sample.m_Magazine, sample.m_iAmmo);
			}

			samples.Insert(sample);
		}

		m_aSamples = samples;
	}

	//------------------------------------------------------------------------------------------------
	protected bool AddShooter(IEntity entity)
	{
		if (entity.FindComponent(BaseWeaponManagerComponent))
			m_aFound.Insert(entity);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected GDC_FirstShotSample FindSample(BaseWeaponManagerComponent weaponManager)
	{
		foreach (GDC_FirstShotSample sample : m_aSamples)
		{
			if (sample.m_WeaponManager == weaponManager)
				return sample;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected void Poll()
	{
		if (m_bDone)
			return;

		foreach (GDC_FirstShotSample sample : m_aSamples)
		{
			if (!sample.m_WeaponManager)
				continue;

			BaseMagazineComponent magazine;
			int ammo;
			ReadAmmo(sample.m_WeaponManager, magazine, ammo);

			bool shot = magazine && magazine == sample.m_Magazine && ammo < sample.m_iAmmo;
			sample.m_Magazine = magazine;
			sample.m_iAmmo = ammo;

			if (shot)
			{
				OnShot(sample.m_WeaponManager.GetOwner());
				return;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ReadAmmo(BaseWeaponManagerComponent weaponManager, out BaseMagazineComponent magazine, out int ammo)
	{
		magazine = null;
		ammo = 0;
		if (!weaponManager)
			return;

		BaseWeaponComponent weapon = weaponManager.GetCurrentWeapon();
		if (!weapon)
			return;

		magazine = weapon.GetCurrentMagazine();
		if (magazine)
			ammo = magazine.GetAmmoCount();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnShot(IEntity shooter)
	{
		m_bDone = true;
		Print(string.Format("GDC_FirstShotFlagEntity %1: first shot by %2, setting flag %3.", GetName(), shooter, m_sFlagName), LogLevel.NORMAL);

		TILW_MissionFrameworkEntity framework = TILW_MissionFrameworkEntity.GetInstance();
		if (framework)
			framework.AdjustMissionFlag(m_sFlagName, true);

		Stop();
	}

	//------------------------------------------------------------------------------------------------
	protected void Stop()
	{
		if (!GetGame() || !GetGame().GetCallqueue())
			return;

		GetGame().GetCallqueue().Remove(Scan);
		GetGame().GetCallqueue().Remove(Poll);
	}
}
