#include <math.h>
#include <string.h>

#include "..\Shared\DLLBase.h"
#include "..\Shared\MPVehicles.h"
#include "..\Shared\SubMission.h"
#include "..\Shared\Taunts.h"
#include "..\Shared\StartingVehicles.h"
#include "..\Shared\DLLUtils.h"

#include "StratInstant.h"

extern bool CheckedSVar3;

#define VEHICLE_SPACING_DISTANCE (20.0f)
#define MAX_TEAMS 16
#define MAX_MULTIPLAYER_TEAMS 2

// ---------- Scoring Values-- these are delta scores, added to current score --------
const int ScoreForKillingCraft = 5;
const int ScoreForKillingPerson = 10;
const int ScoreForDyingAsCraft = -2;
const int ScoreForDyingAsPerson = -5;
const int ScoreForWinning = 100;
// -----------------------------------------------

const float RespawnDistanceAwayXZRange = 32.f;
const float RespawnDistanceAwayYRange = 8.f;
const float RespawnPilotHeight = 200.0f;
const float AllyMinRadiusAway = 30.0f;
const float AllyMaxRadiusAway = 60.0f;
const float MaxVerticalDisplacement = 10.0f;
const float PI = 3.141592654f;

const int MaxSpawnKillTime = 15;
const int MaxRetries=32;

char TempMsgString[1024];

static char TempODFName[64];
static SubMission *subMission = NULL;

StratInstant::StratInstant(void)
{
	m_GameTPS = BZCC_DEFAULT_TPS;
	EnableHighTPS(m_GameTPS);
	AllowRandomTracks(true);

	b_count = &b_last - &b_first - 1;
	b_array = &b_first + 1;

	f_count = &f_last - &f_first - 1;
	f_array = &f_first +1;

	h_array = &h_first + 1;
	h_count = &h_last - &h_first - 1;

	i_count = &i_last - &i_first - 1;
	i_array = &i_first + 1;
}

StratInstant::~StratInstant()
{
	delete subMission;
	subMission = NULL;
}

const char* StratInstant::GetNextRandomVehicleODF(int Team)
{
	return GetPlayerODF(Team);
}

void StratInstant::AddObject(Handle h)
{
	subMission->AddObject(h, m_CreatingStartingVehicles, m_RecyclerHandles);
}

void StratInstant::DeleteObject(Handle h)
{
	subMission->DeleteObject(h);
}

const char *StratInstant::GetInitialPlayerVehicleODF(int Team)
{
	return GetPlayerODF(Team);
}

const char *StratInstant::GetInitialPlayerPilotODF(char Race)
{
	if (m_RespawnWithSniper)
	{
		strcpy_s(TempODFName, "ispilo");
	}
	else
	{
		strcpy_s(TempODFName, "isuser_m");
	}

	TempODFName[0] = Race;
	return TempODFName;
}

const char *StratInstant::GetInitialRecyclerODF(char Race)
{
	const char* pContents = DLLUtils::GetCheckedNetworkSvar(5, NETLIST_Recyclers);

	if ((pContents != NULL) && (pContents[0] != '\0'))
	{
		strncpy_s(TempODFName, pContents, sizeof(TempODFName) - 1);
	}
	else
	{
		strcpy_s(TempODFName, "ivrecy_m");
	}

	TempODFName[0] = Race;
	return TempODFName;
}

const char *StratInstant::GetInitialScavengerODF(char Race)
{
	strcpy_s(TempODFName, "ivscav");
	TempODFName[0]=Race;
	return TempODFName;
}

const char *StratInstant::GetInitialConstructorODF(char Race)
{
	strcpy_s(TempODFName, "ivcons");
	TempODFName[0]=Race;
	return TempODFName;
}

const char *StratInstant::GetInitialHealerODF(char Race)
{
	strcpy_s(TempODFName, "ivserv");
	TempODFName[0]=Race;
	return TempODFName;
}

void StratInstant::SetupTeam(int Team)
{
	if ((Team < 1) || (Team >= MAX_TEAMS))
	{
		return;
	}

	if ((IsTeamplayOn()) && (m_TeamIsSetUp[Team]))
	{
		return;
	}

	if (Team == 1)
	{
		DoTaunt(TAUNTS_GameStart);
	}

	char TeamRace = GetRaceOfTeam(Team);

	if (IsTeamplayOn())
	{
		SetMPTeamRace(WhichTeamGroup(Team), TeamRace);
	}

	Vector Where = GetRandomSpawnpoint(Team);

	m_TeamPos[3 * Team + 0] = Where.x;
	m_TeamPos[3 * Team + 1] = Where.y;
	m_TeamPos[3 * Team + 2] = Where.z;

	if (GetObjectByTeamSlot(Team, DLL_TEAM_SLOT_RECYCLER) == 0)
	{
		Where = GetPositionNear(Where, VEHICLE_SPACING_DISTANCE, 2 * VEHICLE_SPACING_DISTANCE);
		int VehicleH;
		VehicleH = BuildObject(GetInitialRecyclerODF(TeamRace), Team, Where);
		SetRandomHeadingAngle(VehicleH);
		m_RecyclerHandles[Team] = VehicleH;
		SetGroup(VehicleH, 0);
	}

	Where.x = m_TeamPos[3 * Team + 0];
	Where.y = m_TeamPos[3 * Team + 1];
	Where.z = m_TeamPos[3 * Team + 2];

	m_CreatingStartingVehicles = true;
	StartingVehicleManager::CreateVehicles(Team, TeamRace, m_StartingVehiclesMask, Where);
	m_CreatingStartingVehicles = false;

	SetScrap(Team, 40);

	if (IsTeamplayOn())
	{
		for (int i = GetFirstAlliedTeam(Team); i <= GetLastAlliedTeam(Team); i++)
		{
			if (i != Team)
			{
				Vector NewPosition = GetPositionNear(Where, AllyMinRadiusAway, AllyMaxRadiusAway);
				m_TeamPos[3 * i + 0] = NewPosition.x;
				m_TeamPos[3 * i + 1] = NewPosition.y;
				m_TeamPos[3 * i + 2] = NewPosition.z;
			}
		}
	}

	m_TeamIsSetUp[Team] = true;
}

Handle StratInstant::SetupPlayer(int Team)
{
	Handle PlayerH = 0;
	Vector Where;

	if ((Team < 0) || (Team >= MAX_TEAMS))
	{
		return 0;
	}

	m_SpawnedAtTime[Team] = m_ElapsedGameTime;

	int TeamBlock = WhichTeamGroup(Team);

	if ((!IsTeamplayOn()) || (TeamBlock < 0))
	{
		SetupTeam(Team);

		Where.x = m_TeamPos[3 * Team + 0];
		Where.z = m_TeamPos[3 * Team + 2];
		Where.y = TerrainFindFloor(Where.x, Where.z) + 1.0f;
	}
	else
	{
		SetupTeam(GetCommanderTeam(Team));

		Where.x = m_TeamPos[3 * Team + 0];
		Where.z = m_TeamPos[3 * Team + 2];
		Where.y = TerrainFindFloor(Where.x, Where.z) + 1.0f;
	}

	PlayerH = BuildObject(GetPlayerODF(Team), Team, Where);
	SetRandomHeadingAngle(PlayerH);

	if (!Team)
	{
		MakeInert(PlayerH);
	}

	return PlayerH;
}

void StratInstant::Init(void)
{
	Handle PlayerH = 0;
	Handle PlayerEntryH = 0;

	if (i_array)
	{
		memset(i_array, 0, i_count * sizeof(int));
	}
	if (f_array)
	{
		memset(f_array, 0, f_count*sizeof(float));
	}
	if (h_array)
	{
		memset(h_array, 0, h_count*sizeof(Handle));
	}
	if (b_array)
	{
		memset(b_array, 0, b_count*sizeof(bool));
	}

	m_DidInit = true;
	StartingVehicleManager::Init();

	{
		const char* pMapName = GetVarItemStr("network.session.svar0");
		char mapTrnFile[128];
		strcpy_s(mapTrnFile, pMapName);
		char* pDot = strrchr(mapTrnFile, '.');
		if (pDot)
		{
			*pDot = 0;
			strcat_s(mapTrnFile, ".trn");
			OpenODF(mapTrnFile);
			GetODFBool(mapTrnFile, "DLL", "RespawnAtLowAltitude", &m_RespawnAtLowAltitude, false);
			CloseODF(mapTrnFile);
		}
	}

	m_KillLimit = GetVarItemInt("network.session.ivar0");
	m_TotalGameTime = GetVarItemInt("network.session.ivar1");
	m_StartingVehiclesMask = GetVarItemInt("network.session.ivar7");
	m_PointsForAIKill = (GetVarItemInt("network.session.ivar14") != 0);
	m_KillForAIKill = (GetVarItemInt("network.session.ivar15") != 0);
	m_RespawnWithSniper = (GetVarItemInt("network.session.ivar16") != 0);
	m_bIsFriendlyFireOn = (GetVarItemInt("network.session.ivar32") != 0);

	PlayerEntryH = GetPlayerHandle();

	if (PlayerEntryH)
	{
		RemoveObject(PlayerEntryH);
	}

	if ((ImServer()) || (!IsNetworkOn()))
	{
		m_ElapsedGameTime = 0;
		m_LastTauntPrintedAt = -2000;
		InitTaunts(&m_ElapsedGameTime, &m_LastTauntPrintedAt, &m_GameTPS);

		if (!m_RemainingGameTime)
		{
			m_RemainingGameTime = m_TotalGameTime * 60 * m_GameTPS;
		}
	}

	int LocalTeamNum = GetLocalPlayerTeamNumber();
	PlayerH=SetupPlayer(LocalTeamNum);
	SetAsUser(PlayerH, LocalTeamNum);
	AddPilotByHandle(PlayerH);
}

void StratInstant::UpdateGameTime(void)
{
	m_ElapsedGameTime++;

	if (m_RemainingGameTime > 0)
	{
		m_RemainingGameTime--;

		if (!(m_RemainingGameTime % m_GameTPS))
		{
			int Seconds = m_RemainingGameTime / m_GameTPS;
			int Minutes = Seconds / 60;
			int Hours = Minutes / 60;

			Seconds %= 60;
			Minutes %= 60;

			if (Hours)
			{
				sprintf_s(TempMsgString, GetBZCCLocalizedString("mission", "Time Left %d:%02d:%02d\n"), Hours, Minutes, Seconds);
			}
			else
			{
				sprintf_s(TempMsgString, GetBZCCLocalizedString("mission", "Time Left %d:%02d\n"), Minutes, Seconds);
			}

			SetTimerBox(TempMsgString);

			if (Hours == 0)
			{
				if ((Seconds == 0) && ((Minutes <= 10) || (!(Minutes % 5))))
				{
					AddToMessagesBox(TempMsgString);
				}
				else
				{
					if ((Minutes == 0) && (!(Seconds % 5)))
					{
						AddToMessagesBox(TempMsgString);
					}
				}
			}
		}

		if (!m_RemainingGameTime)
		{
			NoteGameoverByTimelimit();
			DoGameover(10.0f);
		}
	}
	else 
	{
		if (!(m_ElapsedGameTime % m_GameTPS))
		{

			int Seconds = m_ElapsedGameTime / m_GameTPS;
			int Minutes = Seconds / 60;
			int Hours = Minutes / 60;

			Seconds %= 60;
			Minutes %= 60;

			if (Hours)
			{
				sprintf_s(TempMsgString, GetBZCCLocalizedString("mission", "Mission Time %d:%02d:%02d"), Hours, Minutes, Seconds);
			}
			else
			{
				sprintf_s(TempMsgString, GetBZCCLocalizedString("mission", "Mission Time %d:%02d"), Minutes, Seconds);
			}

			SetTimerBox(TempMsgString);
		}
	}
}

void StratInstant::ExecuteCheckIfGameOver(void)
{
	if (m_GameOver)
	{
		return;
	}

	const float endDelta = 10.0f;
	int i, NumFunctioningTeams = 0;
	bool TeamIsFunctioning[MAX_TEAMS];

	memset(TeamIsFunctioning, 0, sizeof(TeamIsFunctioning));

	for (i = 0; i < MAX_TEAMS; i++)
	{
		if (m_TeamIsSetUp[i])
		{
			bool Functioning = false;
			Handle TempH = m_RecyclerHandles[i];

			if ((!IsAlive(TempH)) || (TempH == 0))
			{
				m_RecyclerHandles[i] = 0;
			}
			else
			{
				Functioning = true;
			}

			Handle RecyH = GetObjectByTeamSlot(i, DLL_TEAM_SLOT_RECYCLER);

			if (RecyH)
			{
				Functioning = true;

				if ((!m_NotedRecyclerLocation[i]) || (!(m_ElapsedGameTime & 0xFF)))
				{
					m_NotedRecyclerLocation[i] = true;
					Vector RecyPos;
					GetPosition(RecyH, RecyPos);
					m_TeamPos[3 * i + 0] = RecyPos.x;
					m_TeamPos[3 * i + 1] = RecyPos.y;
					m_TeamPos[3 * i + 2] = RecyPos.z;

					if (IsTeamplayOn())
					{
						for (int jj = GetFirstAlliedTeam(i); jj <= GetLastAlliedTeam(i); jj++)
						{
							m_TeamPos[3 * jj + 0] = RecyPos.x;
							m_TeamPos[3 * jj + 1] = RecyPos.y;
							m_TeamPos[3 * jj + 2] = RecyPos.z;
						}
					}
				}
			}
			else
			{
				if (GetObjectByTeamSlot(i, DLL_TEAM_SLOT_FACTORY) != 0)
				{
					Functioning = true;
				}
			}

			if (Functioning)
			{
				TeamIsFunctioning[i] = true;
				NumFunctioningTeams++;
			}
		}
	}

	if (NumFunctioningTeams > 1)
	{
		m_HadMultipleFunctioningTeams=true;
		return;
	}

	if ((NumFunctioningTeams == 0) && (m_ElapsedGameTime > (m_GameTPS / 2)))
	{
		NoteGameoverByNoBases();
		DoGameover(endDelta);
		m_GameOver = true;
	}
	else
	{
		if ((m_HadMultipleFunctioningTeams) && (NumFunctioningTeams == 1))
		{
			if (IsTeamplayOn())
			{
				int WinningTeamgroup = -1;

				for (i = 0; i < MAX_TEAMS; i++)
				{
					if (TeamIsFunctioning[i])
					{
						if (i == 1)
						{
							DoTaunt(TAUNTS_CPURecyDestroyed);
						}
						else if (i == 6)
						{
							DoTaunt(TAUNTS_HumanRecyDestroyed);
						}

						WinningTeamgroup = WhichTeamGroup(i);
						NoteGameoverByLastTeamWithBase(WinningTeamgroup);
					}
				}

				for (i = 0; i < MAX_TEAMS; i++)
				{
					if (WhichTeamGroup(i) == WinningTeamgroup)
					{
						AddScore(GetPlayerHandle(i), ScoreForWinning);
					}
				}
			}
			else 
			{
				NoteGameoverByLastWithBase(GetPlayerHandle(1));

				for (i = 0; i < MAX_TEAMS; i++)
				{
					if (TeamIsFunctioning[i])
					{
						NoteGameoverByLastWithBase(GetPlayerHandle(i));
						AddScore(GetPlayerHandle(i), ScoreForWinning);
					}
				}
			}

			DoGameover(endDelta);
			m_GameOver = true;
		}
	}
}

void StratInstant::Execute(void)
{
	if (!m_DidInit)
	{
		Init();
	}

	ExecuteCheckIfGameOver();
	UpdateGameTime();
	subMission->Execute(m_TeamIsSetUp, m_RecyclerHandles);
}

bool StratInstant::AddPlayer(DPID id, int Team, bool IsNewPlayer)
{
	if (!m_DidInit)
	{
		Init();
	}
	else if (IsNewPlayer)
	{
		DoTaunt(TAUNTS_NewHuman);
	}

	if (IsNewPlayer)
	{
		Handle PlayerH = SetupPlayer(Team);
		SetAsUser(PlayerH, Team);
		AddPilotByHandle(PlayerH);
	}

	return 1;
}

void StratInstant::DeletePlayer(DPID id)
{
	DoTaunt(TAUNTS_LeftHuman);
}

EjectKillRetCodes StratInstant::RespawnPilot(Handle DeadObjectHandle, int Team)
{
	Vector Where;

	if ((Team < 1) || (Team >= MAX_TEAMS))
	{
		Where = GetSafestSpawnpoint();
	}
	else
	{
		Where.x = m_TeamPos[3 * Team + 0];
		Where.y = m_TeamPos[3 * Team + 1];
		Where.z = m_TeamPos[3 * Team + 2];
		m_SpawnedAtTime[Team] = m_ElapsedGameTime;
	}

	Vector OldPos;
	GetPosition2(DeadObjectHandle, OldPos);

	float respawnHeight = RespawnPilotHeight;

	if ((fabsf(OldPos.x) > 0.01f) && (fabsf(OldPos.z) > 0.01f))
	{
		const float dx = OldPos.x - Where.x;
		const float dz = OldPos.z - Where.z;
		const float distanceAway = sqrtf((dx * dx) + (dz * dz));

		if (distanceAway < 100.f)
		{
			respawnHeight = 35.f;
		}
		else
		{
			const int numAllies = DLLUtils::CountAlliedPlayers(Team);
			respawnHeight = 30.f + (sqrtf(distanceAway) * 1.25f);
			const float minRespawnHeight = 40.0f;
			const float maxRespawnHeight = 72.0f + (15.0f * numAllies);

			if (respawnHeight < minRespawnHeight)
			{
				respawnHeight = minRespawnHeight;
			}
			else if (respawnHeight > maxRespawnHeight)
			{
				respawnHeight = maxRespawnHeight;
			}
		}
	}

	if (m_RespawnAtLowAltitude)
	{
		respawnHeight = 2.0f;
	}

	const int Grp = WhichTeamGroup(Team);

	if (Grp != 0)
	{
		respawnHeight += 600.0f;
	}

	Where.x += (GetRandomFloat(1.f) - 0.5f) * (2.f * RespawnDistanceAwayXZRange);
	Where.z += (GetRandomFloat(1.f) - 0.5f) * (2.f * RespawnDistanceAwayXZRange);

	{
		const float curFloor = TerrainFindFloor(Where.x, Where.z) + 2.5f;

		if (Where.y < curFloor)
		{
			Where.y = curFloor;
		}
	}

	Where.y += respawnHeight;
	Where.y += GetRandomFloat(1.f) * RespawnDistanceAwayYRange;

	Handle NewPerson = BuildObject(GetInitialPlayerPilotODF(GetRaceOfTeam(Team)), Team, Where);
	SetAsUser(NewPerson, Team);
	AddPilotByHandle(NewPerson);
	SetRandomHeadingAngle(NewPerson);

	if (!Team)
	{
		MakeInert(NewPerson);
	}

	return DLLHandled;
}

EjectKillRetCodes StratInstant::DeadObject(int DeadObjectHandle, int KillersHandle, bool isDeadPerson, bool isDeadAI)
{
	const int deadTeam = GetTeamNum(DeadObjectHandle);
	bool isSpawnKill = false;
	int SpawnKillMultiplier = 1;

	if (deadTeam != 0)
	{
		const int spawnKillTime = MaxSpawnKillTime * m_GameTPS;

		isSpawnKill = (DeadObjectHandle != KillersHandle) &&
			(!isDeadAI) &&
			(deadTeam > 0) && (deadTeam < MAX_TEAMS) &&
			(m_SpawnedAtTime[deadTeam] > 0) &&
			((m_ElapsedGameTime - m_SpawnedAtTime[deadTeam]) < spawnKillTime);

		if (isSpawnKill)
		{
			SpawnKillMultiplier = -1;
			sprintf_s(TempMsgString, GetBZCCLocalizedString("mission", "Spawn kill by %s on %s\n"), GetPlayerName(KillersHandle), GetPlayerName(DeadObjectHandle));
			AddToMessagesBox(TempMsgString);
		}

		if ((DeadObjectHandle != KillersHandle) && (!IsAlly(DeadObjectHandle, KillersHandle)))
		{
			if ((!isDeadAI) || (m_KillForAIKill))
			{
				AddKills(KillersHandle, SpawnKillMultiplier);
			}

			if ((!isDeadAI) || (m_PointsForAIKill))
			{
				if (isDeadPerson)
				{
					AddScore(KillersHandle, ScoreForKillingPerson * SpawnKillMultiplier);
				}
				else
				{
					AddScore(KillersHandle, ScoreForKillingCraft * SpawnKillMultiplier);
				}
			}
		}
		else
		{
			if ((!isDeadAI) || (m_KillForAIKill))
			{
				AddKills(KillersHandle, -SpawnKillMultiplier);
			}

			if ((!isDeadAI) || (m_PointsForAIKill))
			{
				if (isDeadPerson)
				{
					AddScore(KillersHandle, -ScoreForKillingPerson * SpawnKillMultiplier);
				}
				else
				{
					AddScore(KillersHandle, -ScoreForKillingCraft * SpawnKillMultiplier);
				}
			}
		}

		AddDeaths(DeadObjectHandle, SpawnKillMultiplier);

		if (isDeadPerson)
		{
			AddScore(DeadObjectHandle, ScoreForDyingAsPerson * SpawnKillMultiplier);
		}
		else
		{
			AddScore(DeadObjectHandle, ScoreForDyingAsCraft * SpawnKillMultiplier);
		}

		if ((m_KillLimit) && (GetKills(KillersHandle) >= m_KillLimit))
		{
			NoteGameoverByKillLimit(KillersHandle);
			DoGameover(10.0f);
		}
	}
	else
	{
		return DoEjectPilot;
	}

	if (isDeadAI)
	{
		if (isDeadPerson)
		{
			return DLLHandled;
		}
		else
		{
			return DoEjectPilot;
		}
	}
	else
	{
		if ((deadTeam > 0) && (deadTeam < 6))
		{
			DoTaunt(TAUNTS_HumanShipDestroyed);
		}

		if (isDeadPerson)
		{
			return RespawnPilot(DeadObjectHandle, deadTeam);
		}
		else
		{
			return DoEjectPilot;
		}
	}
}

EjectKillRetCodes StratInstant::PlayerEjected(Handle DeadObjectHandle)
{
	int deadTeam = GetTeamNum(DeadObjectHandle);

	if (deadTeam == 0)
	{
		return DLLHandled;
	}

	AddDeaths(DeadObjectHandle, 1);
	AddKills(DeadObjectHandle, -1);
	AddScore(DeadObjectHandle, ScoreForDyingAsCraft-ScoreForKillingCraft);

	return DoEjectPilot;
}

EjectKillRetCodes StratInstant::ObjectKilled(int DeadObjectHandle, int KillersHandle)
{
	if (GetCurWorld() != 0)
	{
		return DoEjectPilot;
	}

	bool isDeadAI = !IsPlayer(DeadObjectHandle);
	bool isDeadPerson = IsPerson(DeadObjectHandle);
	int deadTeam = GetTeamNum(DeadObjectHandle);

	if (deadTeam == 0)
	{
		return DoEjectPilot;
	}

	if (((deadTeam > 0) && (deadTeam < 6)) && (!isDeadAI))
	{
		DoTaunt(TAUNTS_HumanShipDestroyed);
	}

	return DeadObject(DeadObjectHandle, KillersHandle, isDeadPerson, isDeadAI);
}

EjectKillRetCodes StratInstant::ObjectSniped(int DeadObjectHandle, int KillersHandle)
{
	if (GetCurWorld() != 0)
	{
		return DLLHandled;
	}

	const bool isDeadAI = !IsPlayer(DeadObjectHandle);

	return DeadObject(DeadObjectHandle, KillersHandle, true, isDeadAI);
}

bool StratInstant::Load(bool missionSave)
{
	EnableHighTPS(m_GameTPS);

	WantBotKillMessages();

	StartingVehicleManager::Load(missionSave);

	if (missionSave)
	{
		int i;

		if ((b_array) && (b_count))
		{
			for (i = 0; i < b_count; i++)
			{
				b_array[i] = false;
			}
		}

		if ((f_array) && (f_count))
		{
			for (i = 0; i < f_count; i++)
			{
				f_array[i] = 0.0f;
			}
		}

		if ((h_array) && (h_count))
		{
			for (i = 0; i < h_count; i++)
			{
				h_array[i] = 0;
			}
		}

		if ((i_array) && (i_count))
		{
			for (i = 0; i < i_count; i++)
			{
				i_array[i] = 0;
			}
		}

		subMission->Load(missionSave);

		InitTaunts(&m_ElapsedGameTime, &m_LastTauntPrintedAt, &m_GameTPS);

		return true;
	}

	bool ret = true;

	if (b_array != NULL)
	{
		Read(b_array, b_count);
	}

	if (f_array != NULL)
	{
		Read(f_array, f_count);
	}

	if (h_array != NULL)
	{
		Read(h_array, h_count);
	}

	if (i_array != NULL)
	{
		Read(i_array, i_count);
	}

	subMission->Load(missionSave);

	return ret;
}

bool StratInstant::PostLoad(bool missionSave)
{
	if (missionSave)
	{
		return true;
	}

	bool ret = true;

	ConvertHandles(h_array, h_count);

	subMission->PostLoad(missionSave);
	CheckedSVar3 = false;

	return ret;
}

bool StratInstant::Save(bool missionSave)
{
	StartingVehicleManager::Save(missionSave);

	if (missionSave)
	{
		return true;
	}

	bool ret = true;

	if (b_array != NULL)
	{
		Write(b_array, b_count);
	}

	if (f_array != NULL)
	{
		Write(f_array, f_count);
	}

	if (h_array != NULL)
	{
		Write(h_array, h_count);
	}

	if (i_array != NULL)
	{
		Write(i_array, i_count);
	}

	subMission->Save(missionSave);

	return ret;
}

PreSnipeReturnCodes StratInstant::PreSnipe(const int curWorld, Handle shooterHandle, Handle victimHandle, int ordnanceTeam, const char* pOrdnanceODF)
{
	if (!m_bIsFriendlyFireOn)
	{
		const TEAMRELATIONSHIP relationship = GetTeamRelationship(shooterHandle, victimHandle);

		if ((relationship == TEAMRELATIONSHIP_ALLIEDTEAM))
		{
			if (IsPlayer(victimHandle) || (GetTeamNum(victimHandle) != 0))
			{
				return PRESNIPE_ONLYBULLETHIT;
			}
		}

		SetPerceivedTeam(victimHandle, 0);
	}

	return PRESNIPE_KILLPILOT;
}

PreGetInReturnCodes StratInstant::PreGetIn(const int curWorld, Handle pilotHandle, Handle emptyCraftHandle)
{
	const TEAMRELATIONSHIP relationship = GetTeamRelationship(pilotHandle, emptyCraftHandle);

	if ((relationship == TEAMRELATIONSHIP_ALLIEDTEAM) && (!IsPlayer(pilotHandle)))
	{
		SetTeamNum(pilotHandle, GetTeamNum(emptyCraftHandle));
	}

	return PREGETIN_ALLOW;
}

DLLBase *BuildMission(void)
{
	subMission = BuildSubMission();
	return new StratInstant;
}