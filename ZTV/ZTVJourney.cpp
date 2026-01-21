#include "ZTVJourney.h"

#include <string.h>
#include "..\Shared\Taunts.h"
#include "..\Shared\TRNAllies.h"
#include "..\Shared\DLLUtils.h"
#include <string>
#include "../Shared/SPMission.h"

const float kfSIEGE_DISTANCE = 250.0f;
const int difficulty = 2;
std::string AIPTypeExtensions = "0123als"; // AIPType above is offset in this string table

char CustomAIPNameBase[256];
bool CheckedSVar3 = false;

static int IsRecyclerODF(Handle h)
{
	if (h == 0)
	{
		return 0;
	}

	char ODFName[64];
	GetObjInfo(h, Get_CFG, ODFName);

	char ObjClass[64];
	GetObjInfo(h, Get_GOClass, ObjClass);

	if (_stricmp(ObjClass, "CLASS_RECYCLERVEHICLE") == 0 || _stricmp(ObjClass, "CLASS_RECYCLER") == 0 || _stricmp(ObjClass, "CLASS_RECYCLERVEHICLEH") == 0)
	{
		return ODFName[0];
	}

	return 0;
}

ZTVJourney::ZTVJourney()
{
	m_GameTPS = BZCC_DEFAULT_TPS;

	EnableHighTPS(m_GameTPS);
	AllowRandomTracks(true); // If the user wants random music, we're fine with that.

	b_count = &b_last - &b_first - 1;
	b_array = &b_first + 1;

	f_count = &f_last - &f_first - 1;
	f_array = &f_first + 1;

	h_count = &h_last - &h_first - 1;
	h_array = &h_first + 1;

	i_count = &i_last - &i_first - 1;
	i_array = &i_first + 1;

	if (i_array)
	{
		memset(i_array, 0, i_count*sizeof(int));
	}

	if (f_array)
	{
		memset(f_array, 0, f_count * sizeof(float));
	}

	if (h_array)
	{
		memset(h_array, 0, h_count * sizeof(Handle));
	}

	if (b_array)
	{
		memset(b_array, 0, b_count * sizeof(bool));
	}

	TRNAllies::SetupTRNAllies(GetMapTRNFilename());
}

ZTVJourney::~ZTVJourney(void)
{
	CleanupTaunts(); // Cleanup Taunt memory allocation. -GBD
}

Handle ZTVJourney::BuildStartingVehicle(int aTeam, int aRace, char *ODF1, char *ODF2, char *Where, int aGrp)
{
	char TempODF[64];

	strcpy_s(TempODF, ODF1);
	TempODF[0] = (char)aRace;
	if(!DoesODFExist(TempODF))
	{
		// fallback to ODF2
		strcpy_s(TempODF, ODF2);
		TempODF[0] = (char)aRace;
	}

	Handle h = BuildObject(TempODF, aTeam, Where);
	if((h != 0) && (aGrp >= 0))
		SetGroup(h, aGrp);
	return h;
}

Handle ZTVJourney::BuildStartingVehicle(int aTeam, int aRace, char *ODF1, char *ODF2, Vector Where, int aGrp)
{
	char TempODF[64];

	strcpy_s(TempODF, ODF1);
	TempODF[0] = (char)aRace;
	if (!DoesODFExist(TempODF))
	{
		// doesn't exist, so fallback to ODF2
		strcpy_s(TempODF, ODF2);
		TempODF[0] = (char)aRace;
	}

	Handle h = BuildObject(TempODF, aTeam, Where);
	if (h != 0)
	{
		if (aGrp == -2)
			SetBestGroup(h); // Set Best group instead. -GBD
		else if (aGrp >= 0)
			SetGroup(h, aGrp);
	}
	return h;
}

void ZTVJourney::SetupExtraVehicles(void)
{
	int pathCount;
	char **pathNames;
	GetAiPaths(pathCount, pathNames);

	char cCPUTeamRace = (char) m_CPUTeamRace;
	char cHumanTeamRace = (char) m_HumanTeamRace;
	size_t len;

	m_NumCPUScavs = 0; // Nothing in this list now.

	for (int i = 0; i < pathCount; ++i)
	{
		char *Label = pathNames[i];

		if (strncmp(Label, "mpi", 3) == 0)
		{
			const int MaxODFLen = 64;
			char ODF1[MaxODFLen];
			char ODF2[MaxODFLen];

			memset(ODF1, 0, sizeof(ODF1));
			memset(ODF2, 0, sizeof(ODF2));

			char *pUnderscore = strchr(Label, '_');
			if (pUnderscore == NULL)
			{
				continue; // Misformat! No _ found! Bail!
			}

			char *pUnderscore2 = strchr(pUnderscore+1, '_');
			if (pUnderscore2 == NULL)
			{
				strcpy_s(ODF1, pUnderscore+1);
			}
			else
			{
				len = (pUnderscore2 - pUnderscore) - 1;

				if (len > (sizeof(ODF2) - 1))
				{
					len = (sizeof(ODF2) - 1);
				}

				strncpy_s(ODF1, pUnderscore+1, len);
				strcpy_s(ODF2, pUnderscore2+1);
			}

			len = strlen(ODF1);
			if (len > 0 && ODF1[len - 1] == '_')
			{
				ODF1[len - 1] = '\0';
			}

			len = strlen(ODF2);
			if (len > 0 && ODF2[len - 1] == '_')
			{
				ODF2[len - 1] = '\0';
			}

			// For the CPU?
			if (strncmp(Label, "mpic", 4) == 0)
			{
				if (ODF1[0] == cCPUTeamRace)
				{
					BuildObject(ODF1, m_CPUTeamNumber, Label);
				}
				else if (ODF2[0] == cCPUTeamRace)
				{
					BuildObject(ODF2, m_CPUTeamNumber, Label);
				}
			}
			else if (strncmp(Label, "mpiC", 4) == 0)
			{
				if (ODF1[0])
				{
					ODF1[0] = cCPUTeamRace;
					BuildObject(ODF1, m_CPUTeamNumber, Label);
				}
				else if(ODF2[0])
				{
					ODF2[0] = cCPUTeamRace;
					BuildObject(ODF2, m_CPUTeamNumber, Label);
				}
			}
			else if (strncmp(Label, "mpih", 4) == 0)
			{
				// For the human side
				Handle h = 0;

				if (ODF1[0] == cHumanTeamRace)
				{
					h = BuildObject(ODF1, m_StratTeam, Label);
					SetBestGroup(h);
				}
				else if (ODF2[0] == cHumanTeamRace)
				{
					h = BuildObject(ODF2, m_StratTeam, Label);
					SetBestGroup(h);
				}
			}
			else if (strncmp(Label, "mpiH", 4) == 0)
			{
				// For the human side
				Handle h = 0;

				if (ODF1[0])
				{
					ODF1[0] = cHumanTeamRace;
					h = BuildObject(ODF1, m_StratTeam, Label);
					SetBestGroup(h);
				}
				else if (ODF2[0])
				{
					ODF2[0] = cHumanTeamRace;
					h = BuildObject(ODF2, m_StratTeam, Label);
					SetBestGroup(h);
				}
			}
		}
	}
}

void ZTVJourney::SetCPUAIPlan(AIPType Type)
{
	if (!CheckedSVar3)
	{
		const char* pContents = DLLUtils::GetCheckedNetworkSvar(3, NETLIST_AIPs);

		if (pContents == NULL || pContents[0] == '\0')
		{
			// Use the default 1.3 naming scheme if not specified.
			m_UseCustomAIPs = false;
			strcpy_s(CustomAIPNameBase, "stock_");
		}
		else
		{
			m_UseCustomAIPs = true;
			strcpy_s(CustomAIPNameBase, pContents);
		}

		CheckedSVar3 = true;
	}

	if (Type < 0 || Type >= MAX_AIP_TYPE)
	{
		Type = AIPType3; // Default
	}

	// Try to keep AI from getting hung up if user rushes them - NM 7/15/05
	if ((Type > AIPType3 && m_CPUCommBunkerCount == 0) && m_LastCPUPlan <= AIPType3)
	{
		return;
	}

	char AIPFile[256];

	// Check if ZTV is enable for the AIP plan. If not, fall back to Stock.
	if (m_UseCustomAIPs)
	{
		if (m_CPUTeamRace == 'f')
		{
			sprintf_s(AIPFile, "scionztv%c.aip", AIPTypeExtensions[Type]);
		}
		else
		{
			sprintf_s(AIPFile, "isdfztv%c.aip", AIPTypeExtensions[Type]);
		}
	}
	else
	{
		// First pass, try to find an AIP that is designed to use Provides for enemy team, thus it only cares about CPU Race. This makes adding races much easier. -GBD 6/15/17
		sprintf_s(AIPFile, "%s%c_%c.aip", CustomAIPNameBase, (char)m_CPUTeamRace, AIPTypeExtensions[Type]);

		// Fallback to old method if none exists. -GBD 6/15/17
		if (!DoesFileExist(AIPFile))
		{
			sprintf_s(AIPFile, "%s%c%c%c.aip", CustomAIPNameBase, (char)m_CPUTeamRace, (char)m_HumanTeamRace, AIPTypeExtensions[Type]);
		}
	}


	SetPlan(AIPFile, m_CPUTeamNumber);

	m_LastCPUPlan = Type;
	m_SetFirstAIP = true;
}

void ZTVJourney::Setup(void)
{
	SetAutoGroupUnits(false);

	static bool DidInit = false;

	if (!DidInit)
	{
		m_TurretAISkill = GetVarItemInt("network.session.ivar17");
		m_TurretAISkill = clamp(m_TurretAISkill, 0, 3);

		m_NonTurretAISkill = GetVarItemInt("network.session.ivar18");
		m_NonTurretAISkill = clamp(m_NonTurretAISkill, 0, 3);

		m_CPUTurretAISkill = GetVarItemInt("network.session.ivar21");
		m_CPUTurretAISkill = clamp(m_CPUTurretAISkill, 0, 3);

		m_CPUNonTurretAISkill = GetVarItemInt("network.session.ivar22");
		m_CPUNonTurretAISkill = clamp(m_CPUNonTurretAISkill, 0, 3);

		int StartingVehicles = GetVarItemInt("network.session.ivar7");

		m_HumanForce = GetVarItemInt("network.session.ivar23");
		m_HumanForce = clamp(m_HumanForce, 0, 3);

		m_CPUForce = GetVarItemInt("network.session.ivar24");
		m_CPUForce = clamp(m_CPUForce, 0, 3);

		m_FirstAIPSwitchTime = GetVarItemInt("network.session.ivar26");

		if (m_FirstAIPSwitchTime == 0)
		{
			m_FirstAIPSwitchTime = 180;
		}

		if (m_FirstAIPSwitchTime > 0)
		{
			m_FirstAIPSwitchTime *= m_GameTPS; // convert from seconds to sim ticks
		}

		// Credits.
		PrintConsoleMessage("Welcome to ZTV Journey");
		PrintConsoleMessage("Original Creators: Zeeder & TimeVirus");
		PrintConsoleMessage("Map Converted to BZCC by: Gravey");
		PrintConsoleMessage("DLL Recreated by: AI_Unit");
		PrintConsoleMessage("Huge thank you to Nielk1 for reverse engineering the original DLL.");

		// Grab handles from the map.
		m_PlayerDropship = GetHandle("PlayerDropship");
	}

	m_NumHumans = CountPlayers();
	m_StartDone = false;
	m_TimeCount = 1;
	m_CPUReinforcementTime = 200 * m_GameTPS;
	m_HumanReinforcementTime = 250 * m_GameTPS;
	m_CPUTeamNumber = 6;
	m_StratTeam = 1;  // the default
	m_TurnCounter = 0;

	m_IntroMessageTurn = 10 * m_GameTPS;
	m_TVExplosiveMsgTurn = 1175 * m_GameTPS;
	m_ZEExplosiveMsgTurn = 1184 * m_GameTPS;
	m_TVTeamChatMsgTurn = 1190 * m_GameTPS;
	m_FlashbangSpawnTurn = 1199 * m_GameTPS;
	m_RckSlideSpawnTurn = 1200 * m_GameTPS;
	m_SecondObjectiveTurn = 1230 * m_GameTPS;
	m_TVRockFinishThemMsgTurn = 1800 * m_GameTPS;
	m_ZEMiscalculatedMsgTurn = 1809 * m_GameTPS;
	m_TVChangeOfEscapeMsgTurn = 1815 * m_GameTPS;
	m_ZEValiumMsgTurn = 1820 * m_GameTPS;
	m_TVNothingToWorryAboutMsgTurn = 1825 * m_GameTPS;
	m_TVSecondBaseSurpriseMsgTurn = 1830 * m_GameTPS;

	m_SiegeOn = false;
	m_AntiAssault = false;
	m_SiegeCounter = 0;
	m_AssaultCounter = 0;
	m_LateGame = false;
	m_HaveArmory = false;
}

void ZTVJourney::AddObject(Handle h, bool IsStartingVehicles, Handle *pRecyclerHandles)
{
	char ODFName[64];
	GetObjInfo(h, Get_CFG, ODFName);
	char ObjClass[64];
	GetObjInfo(h, Get_GOClass, ObjClass);

	int teamNum = GetTeamNum(h);

	if (m_TurnCounter < 2)
	{
		if (teamNum != m_StratTeam) return;

		int HumanRecyRace = IsRecyclerODF(h);

		if (HumanRecyRace)
		{
			m_HumanTeamRace = HumanRecyRace;
			m_HumanRecycler = h;
		}

		int ShellRace = GetVarItemInt("network.session.ivar13");

		if (ShellRace)
		{
			m_CPUTeamRace = ShellRace;
		}
		else
		{
			Handle TempH = GetObjectByTeamSlot(m_CPUTeamNumber, DLL_TEAM_SLOT_RECYCLER);

			if (TempH != 0)
			{
				int cpuRace = IsRecyclerODF(TempH);

				if (cpuRace != 0)
				{
					m_CPUTeamRace = cpuRace;
				}
			}
			else
			{
				m_CPUTeamRace = 'i';
			}
		}
	}

	if (pRecyclerHandles != NULL)
	{
		bool IsRecyVehicle = (_stricmp(ObjClass, "CLASS_RECYCLERVEHICLE") == 0) || (_stricmp(ObjClass, "CLASS_RECYCLERVEHICLEH") == 0);

		if (IsRecyVehicle)
		{
			if (pRecyclerHandles[teamNum] == 0)
			{
				pRecyclerHandles[teamNum] = h;
			}
		}
	}

	bool IsTurret = (_stricmp(ObjClass, "CLASS_TURRETTANK") == 0);
	m_HaveArmory = (_stricmp(ObjClass, "CLASS_ARMORY") == 0);

	if (teamNum != m_CPUTeamNumber)
	{
		int UseTurretSkill = m_TurretAISkill;
		int UseNonTurretSkill = m_NonTurretAISkill;

		if (IsTurret)
		{
			SetSkill(h, UseTurretSkill);
		}
		else
		{
			SetSkill(h, UseNonTurretSkill);
		}

		if (teamNum == m_StratTeam)
		{
			if (_stricmp(ObjClass, "CLASS_RECYCLER") == 0)
			{
				if (!m_PastAIP0)
				{
					SwitchAIPPast0();
				}
			}
			else
			{
				if (_stricmp(ObjClass, "CLASS_ASSAULTTANK") == 0 || _stricmp(ObjClass, "CLASS_WALKER") == 0)
				{
					++m_AssaultCounter;
				}
			}

			if (!m_PastAIP0 && m_FirstAIPSwitchTime > 0 && m_TurnCounter > m_FirstAIPSwitchTime)
			{
				SwitchAIPPast0();
			}

			if (!IsOdf(h, "ibrecy_zm1") || m_1000FDB8)
			{
				Handle serv = GetHandle("unnamed_fvserv");
				Service(serv, m_CPURecycler, 1);
				Handle servZ = GetHandle("unnamed_fvservz");
				Handle atank = GetHandle("unnamed_fvatank");
				Service(servZ, atank, 1);
			}
			else
			{
				m_1000FDB8 = 1;
				SwitchAIPPast0();
				AddToMessagesBox("Welcome to Long Journey");
			}
		}
	}
	else
	{
		int UseTurretSkill = m_CPUTurretAISkill;
		int UseNonTurretSkill = m_CPUNonTurretAISkill;

		if (IsStartingVehicles)
		{
			if (UseTurretSkill > 0)
			{
				UseTurretSkill--;
			}

			if (UseNonTurretSkill > 0)
			{
				UseNonTurretSkill--;
			}
		}

		if (IsTurret)
		{
			SetSkill(h, UseTurretSkill);
		}
		else
		{
			SetSkill(h, UseNonTurretSkill);

			if (IsOdf(h, "fvtv"))
			{
				m_TimeVirus = h;
				SetSkill(h, 3);

				if (m_HaveArmory)
				{
					GiveWeapon(h, "gdeflect");
					GiveWeapon(h, "gsonic_c");
				}
			}
			else if (IsOdf(h, "fvzeeder"))
			{
				m_Zeeder = h;
				SetSkill(h, 3);

				if (m_HaveArmory)
				{
					GiveWeapon(h, "gshield");
					GiveWeapon(h, "garc_c");
					GiveWeapon(h, "glock_c");
				}
			}
			else if (IsOdf(h, "fvscoutz2"))
			{
				if (m_HaveArmory)
				{
					GiveWeapon(h, "gdeflect");
					GiveWeapon(h, "garc_c");
				}
			}
			else if (IsOdf(h, "fvsentzm1"))
			{
				if (m_HaveArmory)
				{
					GiveWeapon(h, "gshield");
					GiveWeapon(h, "ggauss_c");
				}
			}
		}
	}
}

void ZTVJourney::DeleteObject(Handle h)
{
	if (GetTeamNum(h) == m_CPUTeamNumber)
	{
		char ObjClass[64];
		GetObjInfo(h, Get_GOClass, ObjClass);

		if (_stricmp(ObjClass, "CLASS_ARMORY") == 0)
		{
			m_HaveArmory = false;
		}
	}
}

void ZTVJourney::Execute(bool *pTeamIsSetUp, Handle *pRecyclerHandles)
{
	m_TurnCounter++;

	DoGenericStrategy(pTeamIsSetUp, pRecyclerHandles);

	if (m_TurnCounter % (10 * m_GameTPS) == 0)
	{
		for (int i = 0; i<MAX_TEAMS; i++)
		{
			Handle h = GetPlayerHandle(i);

			if (h)
			{
				int Grp = WhichTeamGroup(i);

				if (Grp != 0)
				{
					Damage(h, (1<<28)+1);
					AddToMessagesBox(GetBZCCLocalizedString("mission", "MPI is limited to 5 humans! No joining the CPU team!"));
				}
			}
		}
	}

	// Run ZTV logic once we have completed the start.
	if (m_StartDone)
	{
		ZTVLogic();
	}
}

void ZTVJourney::DoGenericStrategy(bool *pTeamIsSetUp, Handle *pRecyclerHandles)
{
	m_TimeCount++;

	if (!m_StartDone && m_HumanTeamRace)
	{
		m_StratTeam = 1;
		m_StartDone = true;

		SetupExtraVehicles();

		m_CPURecycler = GetObjectByTeamSlot(m_CPUTeamNumber, DLL_TEAM_SLOT_RECYCLER);

		if (m_CPURecycler == 0)
		{
			char startRecyODF[64];
			const char* pContents = GetVarItemStr("network.session.svar12");

			if ((pContents != NULL) && (pContents[0] != '\0'))
			{
				strncpy_s(startRecyODF, pContents, sizeof(startRecyODF) - 1);
			}
			else
			{
				strcpy_s(startRecyODF, "*vrecycpu");
			}

			startRecyODF[0] = (char)m_CPUTeamRace;

			if (!DoesODFExist(startRecyODF))
			{
				strcpy_s(startRecyODF, "*vrecycpu");
			}

			m_CPURecycler = BuildStartingVehicle(m_CPUTeamNumber, m_CPUTeamRace, startRecyODF, "*vrecy", "RecyclerEnemy");
		}

		pRecyclerHandles[m_CPUTeamNumber] = m_CPURecycler;
		pTeamIsSetUp[m_CPUTeamNumber] = true;

		BuildStartingVehicle(m_CPUTeamNumber, m_CPUTeamRace, "*vturr", "*vturr", "TurretEnemy1");
		BuildStartingVehicle(m_CPUTeamNumber, m_CPUTeamRace, "*vturr", "*vturr", "TurretEnemy2");

		BuildStartingVehicle(m_CPUTeamNumber, m_CPUTeamRace, "*vturr", "*vturr", "gtow2");
		BuildStartingVehicle(m_CPUTeamNumber, m_CPUTeamRace, "*vturr", "*vturr", "gtow3");
		BuildStartingVehicle(m_CPUTeamNumber, m_CPUTeamRace, "*vturr", "*vturr", "gtow4");
		BuildStartingVehicle(m_CPUTeamNumber, m_CPUTeamRace, "*vturr", "*vturr", "gtow5");

		BuildStartingVehicle(m_CPUTeamNumber, m_CPUTeamRace, "*vtank", "*vtank", "TankEnemy1");
		BuildStartingVehicle(m_CPUTeamNumber, m_CPUTeamRace, "*vtank", "*vtank", "TankEnemy2");
		BuildStartingVehicle(m_CPUTeamNumber, m_CPUTeamRace, "*vtank", "*vtank", "TankEnemy3");

		if (!m_PastAIP0)
		{
			SetCPUAIPlan(AIPType0);
		}

		BuildStartingVehicle(m_CPUTeamNumber, m_CPUTeamRace, "*vtank", "*vtank", "TankEnemy1_0");
		BuildStartingVehicle(m_CPUTeamNumber, m_CPUTeamRace, "*vtank", "*vtank", "TankEnemy2_0");
		BuildStartingVehicle(m_CPUTeamNumber, m_CPUTeamRace, "*vtank", "*vtank", "TankEnemy3_0");
		BuildStartingVehicle(m_CPUTeamNumber, m_CPUTeamRace, "*vsent", "*vscout", "SentryEnemy1");
		BuildStartingVehicle(m_CPUTeamNumber, m_CPUTeamRace, "*vsent", "*vscout", "SentryEnemy2");
		BuildStartingVehicle(m_CPUTeamNumber, m_CPUTeamRace, "*vsent", "*vscout", "SentryEnemy3");

		BuildStartingVehicle(m_CPUTeamNumber, m_CPUTeamRace, "*vscav", "*vscav", "ScavengerEnemy");

		// Setup human vehicles here for now until we can figure out how to do it properly.
		Vector humanSpawn = GetPosition("Recycler");

		Handle spawnedUnit = BuildStartingVehicle(m_StratTeam, m_HumanTeamRace, "*vscav", "*vscav", GetPositionNear(humanSpawn, 20, 20));
		SetRandomHeadingAngle(spawnedUnit);
		SetGroup(spawnedUnit, 1);

		spawnedUnit = BuildStartingVehicle(m_StratTeam, m_HumanTeamRace, "*vscav", "*vscav", GetPositionNear(humanSpawn, 20, 20));
		SetRandomHeadingAngle(spawnedUnit);
		SetGroup(spawnedUnit, 2);

		spawnedUnit = BuildStartingVehicle(m_StratTeam, m_HumanTeamRace, "*vscav", "*vscav", GetPositionNear(humanSpawn, 20, 20));
		SetRandomHeadingAngle(spawnedUnit);
		SetGroup(spawnedUnit, 2);

		spawnedUnit = BuildStartingVehicle(m_StratTeam, m_HumanTeamRace, "*vcons", "*vcons", GetPositionNear(humanSpawn, 20, 20));
		SetRandomHeadingAngle(spawnedUnit);
		SetGroup(spawnedUnit, 3);

		spawnedUnit = BuildStartingVehicle(m_StratTeam, m_HumanTeamRace, "*vcons", "*vcons", GetPositionNear(humanSpawn, 20, 20));
		SetRandomHeadingAngle(spawnedUnit);
		SetGroup(spawnedUnit, 4);

		spawnedUnit = BuildStartingVehicle(m_StratTeam, m_HumanTeamRace, "*vserv", "*vserv", GetPositionNear(humanSpawn, 20, 20));
		SetRandomHeadingAngle(spawnedUnit);
		SetGroup(spawnedUnit, 5);

		spawnedUnit = BuildStartingVehicle(m_StratTeam, m_HumanTeamRace, "*vserv", "*vserv", GetPositionNear(humanSpawn, 20, 20));
		SetRandomHeadingAngle(spawnedUnit);
		SetGroup(spawnedUnit, 5);

		const char* PlayerODF = GetPlayerODF(m_StratTeam);
		spawnedUnit = BuildObject(PlayerODF, m_StratTeam, GetPositionNear(humanSpawn, 20, 20));
		SetRandomHeadingAngle(spawnedUnit);
		SetGroup(spawnedUnit, 6);

		SetScrap(m_CPUTeamNumber, 60);
		SetScrap(m_StratTeam, 40);
	}

	if (m_TimeCount % m_CPUReinforcementTime == 0)
		AddScrap(m_CPUTeamNumber, 10);
	if (m_TimeCount % (10 * m_GameTPS) == 0) 
		m_NumHumans = CountPlayers();
	if (m_TimeCount % (11 - m_NumHumans))
		AddScrap(m_CPUTeamNumber, 1);

	// Slightly different mechanic for siege according to the original ZTV code.
	if (!m_SiegeOn)
	{
		if (GetDistance(m_HumanRecycler, "trigger1") <= 500.0)
		{
			BuildObject("wlkzm2mn", m_CPUTeamNumber, "mauler1");
			BuildObject("wlkzm2mn", m_CPUTeamNumber, "mauler2");
			BuildObject("wlkzm3mn", m_CPUTeamNumber, "mauler3");
			BuildObject("wlkzm3mn", m_CPUTeamNumber, "mauler4");
			BuildObject("pxminez3", m_StratTeam, "kiln");
			BuildObject("pxminez4", m_StratTeam, "kiln");

			m_1000FDB8 = true;
			m_SiegeOn = true;

			int v19 = m_TurnCounter & 0x80000001;
			int v18 = m_TurnCounter < 0;

			if (v18)
			{
				v19 = ((v19 - 1) | 0xFFFFFFFE) + 1;
			}

			if (v19)
			{
				if (v19 == 1)
				{
					SetCPUAIPlan(AIPTypeA);
					AddToMessagesBox("AIP A");
				}
			}
			else
			{
				SetCPUAIPlan(AIPTypeS);
				AddToMessagesBox("AIP S");
			}
		}
		else if (GetDistance(m_HumanRecycler, "trigger2") <= 500.0)
		{
			BuildObject("wlkzm2mn", m_CPUTeamNumber, "mauler1");
			BuildObject("wlkzm2mn", m_CPUTeamNumber, "mauler2");
			BuildObject("wlkzm3mn", m_CPUTeamNumber, "mauler3");
			BuildObject("wlkzm3mn", m_CPUTeamNumber, "mauler4");
			BuildObject("pxminez3", m_StratTeam, "kiln");
			BuildObject("pxminez4", m_StratTeam, "kiln");

			m_1000FDB8 = true;
			m_SiegeOn = true;

			int v20 = m_TurnCounter & 0x80000001;
			int v18 = m_TurnCounter < 0;

			if (v18)
			{
				v20 = ((v20 - 1) | 0xFFFFFFFE) + 1;
			}

			if (v20)
			{
				if (v20 == 1)
				{
					SetCPUAIPlan(AIPTypeA);
					AddToMessagesBox("AIP A");
				}
			}
			else
			{
				SetCPUAIPlan(AIPTypeS);
				AddToMessagesBox("AIP S");
			}
		}
	}

	Handle artl = GetHandle("unnamed_fvartlzm3");

	if (IsAlive(artl) && !m_Field54)
	{
		Goto(artl, "archer4", 1);
		m_Field54 = true;
	}

	Handle v22 = GetHandle("unnamed_fvturrz1");

	if (IsAround(v22) && !m_Field4C)
	{
		switch (m_TurnCounter % 4)
		{
			case 0:
			{
				Goto(v22, "turret1", 1);
				m_Field4C = true; // Mark this as done.
				break;
			}
			case 1:
			{
				Goto(v22, "turret2", 1);
				m_Field4C = true; // Mark this as done.
				break;
			}
			case 2:
			{
				Goto(v22, "turret3", 1);
				m_Field4C = true; // Mark this as done.
				break;
			}
			case 3:
			{
				Goto(v22, "turret4", 1);
				m_Field4C = true; // Mark this as done.
				break;
			}
			default:
			{
				break;
			}
		}
	}

	Handle v23 = GetHandle("unnamed_fvartlzm2");

	if (IsAround(v23) && !m_Field50)
	{
		int v24 = m_TurnCounter % 4;

		if (!v24)
		{
			Goto(v23, "archer1", 1);
			m_Field50 = true; // Mark this as done.
		}
		else if (v24 == 1)
		{
			Goto(v23, "archer2", 1);
			m_Field50 = true; // Mark this as done.
		}
	}
}

void ZTVJourney::SwitchAIPPast0()
{
	m_PastAIP0 = true;

	int stratchoice = m_TurnCounter % 3;

	switch (stratchoice)
	{
		case 0:
		{
			SetCPUAIPlan(AIPType1);
			break;
		}
		case 1:
		{
			SetCPUAIPlan(AIPType3);
			break;
		}
		case 2:
		{
			SetCPUAIPlan(AIPType2);
			break;
		}
	}
}

void ZTVJourney::ZTVLogic()
{
	// Probably Turn Number
	int v2 = m_TurnCounter % 2;

	ClearTeamColors();

	if (!m_DropshipDelaySet)
	{
		// Small timer before the dropship takes off.
		m_DropshipDelay = 2.5 * m_GameTPS;

		// Mark this as done.
		m_DropshipDelaySet = true;
	}
	else if (!m_DropshipFlyAway && m_TimeCount % m_DropshipDelay == 0)
	{
		// Start the take-off sequence for the dropship.
		SetAnimation(m_PlayerDropship, "takeoff", 1);

		// Play the dropship sound.
		StartEmitter(m_PlayerDropship, 1);
		StartEmitter(m_PlayerDropship, 2);
		StartSoundEffect("dropleav.wav", m_PlayerDropship);

		// Small timer before the dropship takes off.
		m_DropshipDelay = 15 * m_GameTPS;

		// Mark this as done.
		m_DropshipFlyAway = true;
	}
	else if (!m_DropshipRemoved && m_TimeCount % m_DropshipDelay == 0)
	{
		// Remove the Dropship.
		RemoveObject(m_PlayerDropship);

		// So this is done.
		m_DropshipRemoved = true;
	}

	// Handle specific events at certain times.
	if (m_TurnCounter == m_IntroMessageTurn) 
	{
		AddObjective("Commander, we need a base, and we need it quickly!", GREEN, 4.0);
		Handle v3 = BuildObject("ibnav", 1, "goto1");
		SetObjectiveOn(v3);
		SetObjectiveName(v3, "Base");
	}
	else if (m_TurnCounter == m_TVExplosiveMsgTurn)
	{
		AddToMessagesBox("TIMEVIRUS: Did you set those explosives zeeder?");
	}
	else if (m_TurnCounter == m_ZEExplosiveMsgTurn)
	{
		if (v2)
		{
			if (v2 == 1)
			{
				AddToMessagesBox("ZEEDER: They'll never know what hit'em!");
			}
		}
		else
		{
			AddToMessagesBox("ZEEDER: Of course, I'm a professional");
		}
	}
	else if (m_TurnCounter == m_TVTeamChatMsgTurn)
	{
		AddToMessagesBox("TIMEVIRUS: Then why are we not using teamchat?");
	}
	else if (m_TurnCounter == m_FlashbangSpawnTurn)
	{
		BuildObject("flshbng1", 6, "bang1");
		BuildObject("flshbng2", 6, "bang2");
		BuildObject("flshbng3", 6, "bang3");
		BuildObject("flshbng4", 6, "bang4");
		BuildObject("flshbng5", 6, "bang5");
		BuildObject("flshbng6", 6, "bang6");
		BuildObject("flshbng7", 6, "bang7");
		BuildObject("flshbng8", 6, "bang8");
	}
	else if (m_TurnCounter == m_RckSlideSpawnTurn)
	{
		BuildObject("fvrcksld", 6, "rockslide1");
		BuildObject("fvrckart", 6, "rockrain1");
		BuildObject("fvrcksld", 6, "rockslide2");
		BuildObject("fvrckart", 6, "rockrain2");
		BuildObject("fvrcksld", 6, "rockslide3");
		BuildObject("fvrckart", 6, "rockrain3");
	}
	else if (m_TurnCounter == m_SecondObjectiveTurn)
	{
		BuildObject("pxminez2", 6, "goto2");
		AddObjective("Upgrade your recycler\nto undeploy\nFACTORY must remain standing\nuntil redeployment\nat new location", WHITE, 4.0);
		Handle v4 = BuildObject("ibnav", 1, "goto2");
		SetObjectiveOn(v4);
		SetObjectiveName(v4, "Relocate Base Here");
	}
	else if (m_TurnCounter == m_TVRockFinishThemMsgTurn)
	{
		AddToMessagesBox("TIMEVIRUS: Zeeder, I thought your rocks would finish them?");
	}
	else if (m_TurnCounter == m_ZEMiscalculatedMsgTurn)
	{
		AddToMessagesBox("ZEEDER: I must have miscalculated....");
	}
	else if (m_TurnCounter == m_TVChangeOfEscapeMsgTurn)
	{
		AddToMessagesBox("TIMEVIRUS: Bah!, Now they have a chance to exscape");
	}
	else if (m_TurnCounter == m_ZEValiumMsgTurn)
	{
		AddToMessagesBox("ZEEDER: Someone needs a Valium");
	}
	else if (m_TurnCounter == m_TVNothingToWorryAboutMsgTurn)
	{
		AddToMessagesBox("TIMEVIRUS: Yeah, we have nothing to worry about");
		m_1000E570 = 0.0; // <- Need to figure out the context of this.
	}
	else if (m_TurnCounter == m_TVSecondBaseSurpriseMsgTurn)
	{
		AddToMessagesBox("TIMEVIRUS: Even if they make it to the second base, we still have surprises");
	}

	// Handle some logic for Zeeder and TimeVirus.
	Handle nearestEnemyToTv = GetNearestEnemy(m_TimeVirus);
	int tvCurrentCommand = GetCurrentCommand(m_TimeVirus);

	Handle nearestEnemyToZeeder = GetNearestEnemy(m_Zeeder);
	int zeederCurrentCommand = GetCurrentCommand(m_Zeeder);

	Handle humanBomber = GetHandle("unnamed_ivbomb");

	double humanRecyToTrigger1Dist = GetDistance(m_HumanRecycler, "trigger1");
	double humanRecyToTrigger2Dist = GetDistance(m_HumanRecycler, "trigger2");

	int v12 = m_TurnCounter % 5;

	if ((humanRecyToTrigger1Dist < 500.0 || humanRecyToTrigger2Dist < 500) && !m_Field13)
	{
		m_Field13 = true;
	}

	if (m_Field13) 
	{
		if (IsAlive(m_TimeVirus) && GetHealth(m_TimeVirus) > 0.5 && !tvCurrentCommand)
		{
			Patrol(m_TimeVirus, "patrol2", 1);
			m_1000E570 = true;
		}

		if (IsAlive(m_Zeeder) && IsAlive(m_TimeVirus) && !zeederCurrentCommand)
		{
			Follow(m_Zeeder, m_TimeVirus, 0);
		}

		if (IsAlive(m_TimeVirus) && GetHealth(m_TimeVirus) < 0.45 && m_1000E570)
		{
			Retreat(m_TimeVirus, "dower", 1);
			m_1000E570 = false;

			switch (v12)
			{
				case 0:
				{
					AddToMessagesBox("TIMEVIRUS: You are a punk");
					break;
				}
				case 1:
				{
					AddToMessagesBox("TIMEVIRUS: Where is Zeeder when I need'em");
					break;
				}
				case 2:
				{
					AddToMessagesBox("TIMEVIRUS: alt tabber!!");
					break;
				}
				case 3:
				{
					AddToMessagesBox("Lucky shot...noob");
					break;
				}
				case 4:
				{
					AddToMessagesBox("TIMEVIRUS: Cheaters");
					break;
				}
				default:
				{
					break;
				}
			}
		}
	}
	else 
	{
		if (IsAlive(humanBomber) && !m_10011C0C)
		{
			Attack(m_Zeeder, humanBomber, 1);
			m_10011C0C = true;
		}

		if (IsAlive(m_Zeeder) && IsAlive(m_TimeVirus) && !zeederCurrentCommand)
		{
			Follow(m_Zeeder, m_TimeVirus, 0);
			m_10011C0C = false;

			if (v12)
			{
				if (v12 == 1)
				{
					AddToMessagesBox("ZEEDER: Got Your Back");
				}
				else if (v12 == 2)
				{
					AddToMessagesBox("ZEEDER: Following");
				}
			}
			else 
			{
				AddToMessagesBox("ZEEDER: Why do I have to follow you around?");
			}
		}

		if ((IsOdf(nearestEnemyToTv, "ivscout_vsr") || IsOdf(nearestEnemyToTv, "ivtank_vsr") || IsOdf(nearestEnemyToTv, "ivscoutm_vsr"))
			&& tvCurrentCommand != CMD_ATTACK && GetHealth(m_TimeVirus) > 0.5)
		{
			Attack(m_TimeVirus, nearestEnemyToTv, 1);

			switch (v12)
			{
				case 0:
				{
					AddToMessagesBox("TIMEVIRUS: Look a human, kill it!");
					break;
				}
				case 1:
				{
					AddToMessagesBox("TIMEVIRUS: I'm gonna mess you up kiddo");
					break;
				}
				case 2:
				{
					AddToMessagesBox("TIMEVIRUS: Puny humans");
					break;
				}
				case 3:
				{
					AddToMessagesBox("TIMEVIRUS: You shouldn't have come here");
					break;
				}
				case 4:
				{
					AddToMessagesBox("TIMEVIRUS: You're Dead human");
					break;
				}
				default:
				{
					break;
				}
			}
		}

		if (GetHealth(m_TimeVirus) > 0.5 && !tvCurrentCommand)
		{
			Patrol(m_TimeVirus, "patrol1", 1);
			m_1000E570 = true;
		}

		if (IsAlive(m_TimeVirus) && GetHealth(m_TimeVirus) < 0.45 && m_1000E570)
		{
			Retreat(m_TimeVirus, "dower", 1);
			m_1000E570 = false;

			switch (v12) 
			{
				case 0:
				{
					AddToMessagesBox("TIMEVIRUS: Bah!");
					break;
				}
				case 1:
				{
					AddToMessagesBox("TIMEVIRUS: Lucky shot humans");
					break;
				}
				case 2:
				{
					AddToMessagesBox("TIMEVIRUS: I hate Warpers");
					break;
				}
				case 3:
				{
					AddToMessagesBox("TIMEVIRUS: Ammo......you're so lucky");
					break;
				}
				case 4:
				{
					AddToMessagesBox("TIMEVIRUS: I'll be back");
					break;
				}
				default:
				{
					break;
				}
			}
		}
	}

	Handle v11 = GetHandle("unnamed_fvwing");

	if (GetCurrentCommand(v11) != CMD_ATTACK)
	{
		Patrol(v11, "wingman", 0);
	}
}

EjectKillRetCodes ZTVJourney::PlayerEjected(void)
{
	return DoEjectPilot;
}

EjectKillRetCodes ZTVJourney::PlayerKilled(int)
{
	return DoEjectPilot;
}

SubMission* BuildSubMission(void)
{
	return new ZTVJourney();
}