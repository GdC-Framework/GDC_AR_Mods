// GDC_SCR_CharacterControllerComponent_MissionTest.c
// Path in mod: Scripts/Game/GDC/MissionTests/GDC_SCR_CharacterControllerComponent_MissionTest.c

//! Test-only fire orders, run on the machine that owns the character (see SCR_PlayerController.GDC_TestFire):
//! the character raises its weapon and presses the trigger once per FIRE_PERIOD, so that semi-automatic weapons
//! fire too, and reloads when the magazine is empty. Shots are counted from the ammo of the current muzzle.
//! This addon is only loaded by Tools/MissionTests/run_mission_test.ps1: it is never published.
modded class SCR_CharacterControllerComponent
{
	protected const float GDC_FIRE_PERIOD = 0.6;
	protected const float GDC_TRIGGER_TIME = 0.1;

	protected bool m_bGDC_TestFire;
	protected float m_fGDC_FireClock;
	protected int m_iGDC_LastAmmo = -1;
	protected int m_iGDC_TestShots;

	//------------------------------------------------------------------------------------------------
	//! Starts or stops firing. Owner only.
	void GDC_SetTestFire(bool fire)
	{
		m_bGDC_TestFire = fire;
		m_fGDC_FireClock = 0;
		m_iGDC_LastAmmo = -1;
	}

	//------------------------------------------------------------------------------------------------
	//! \return Shots fired since the first fire order. Owner only.
	int GDC_GetTestShots()
	{
		return m_iGDC_TestShots;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPrepareControls(IEntity owner, ActionManager am, float dt, bool player)
	{
		// Inputs are set before super, as in SCR_CharacterControllerComponent_Test
		if (m_bGDC_TestFire && am)
		{
			m_fGDC_FireClock += dt;
			am.SetActionValue("CharacterWeaponRaised", 1);
			if (Math.Mod(m_fGDC_FireClock, GDC_FIRE_PERIOD) < GDC_TRIGGER_TIME)
				am.SetActionValue("CharacterFire", 1);
		}

		super.OnPrepareControls(owner, am, dt, player);

		if (!m_bGDC_TestFire)
			return;

		BaseWeaponManagerComponent weapons = GetWeaponManagerComponent();
		BaseMuzzleComponent muzzle;
		if (weapons && weapons.GetCurrentWeapon())
			muzzle = weapons.GetCurrentWeapon().GetCurrentMuzzle();

		if (muzzle)
		{
			int ammo = muzzle.GetAmmoCount();
			if (m_iGDC_LastAmmo > ammo)
				m_iGDC_TestShots += m_iGDC_LastAmmo - ammo;

			m_iGDC_LastAmmo = ammo;
			if (ammo == 0 && !IsReloading())
				ReloadWeapon();
		}
	}
}
