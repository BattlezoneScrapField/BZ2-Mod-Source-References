#ifndef ZTVJOURNEY_H__
#define ZTVJOURNEY_H__

#include "..\shared\SubMission.h"

enum AIPType
{
	AIPType0 = 0, 
	AIPType1, 
	AIPType2, 
	AIPType3, 
	AIPTypeA, 
	AIPTypeL, 
	AIPTypeS, 
	MAX_AIP_TYPE, 
};

class ZTVJourney : public SubMission
{
public:
	ZTVJourney(void);
	~ZTVJourney(void);

	void SetCPUAIPlan(AIPType Type);
	void SetupExtraVehicles(void);

	Handle BuildStartingVehicle(int Team, int Race, char *ODF1, char *ODF2, char *Where, int aGrp = -1);
	Handle BuildStartingVehicle(int Team, int Race, char *ODF1, char *ODF2, Vector Where, int aGrp = -1);

	virtual void AddObject(Handle h, bool IsStartingVehicles, Handle *m_RecyclerHandles);
	virtual void DeleteObject(Handle h);
	virtual void Setup(void);
	virtual void Execute(bool *pTeamIsSetUp, Handle *m_RecyclerHandles);
	virtual void DoGenericStrategy(bool *pTeamIsSetUp, Handle *m_RecyclerHandles);
	virtual void SwitchAIPPast0();
	virtual void ZTVLogic();

	virtual EjectKillRetCodes PlayerEjected(void);
	virtual EjectKillRetCodes PlayerKilled(int KillersHandle);

private:
	bool
		b_first, 
		m_StartDone, 
		m_SiegeOn, 
		m_AntiAssault, 
		m_LateGame, 
		m_HaveArmory, 
		m_SetFirstAIP, 
		m_PastAIP0,
		m_TeamIsSetUp[MAX_TEAMS], // Flag if the team is set up, so we know to end the game or not.

		// ZTV Related Booleans that we need to get the context for.
		m_UseCustomAIPs,
		m_Field4C, // Assumed something like "TurretMoved" based on context.
		m_Field13,
		m_Field50, // Assumed something like "ArcherMoved" based on context.
		m_Field54, // Assumed something like "Archer2Moved" based on context.
		m_1000E570,
		m_10011C0C,
		m_1000FDB8,
		m_DropshipDelaySet,
		m_DropshipFlyAway,
		m_DropshipRemoved,

		b_last;

	float
		f_first, 
		f, 
		f_last;

	Handle
		h_first, 
		m_HumanRecycler, 
		m_CPURecycler, 
		m_PlayerDropship,
		m_Zeeder,
		m_TimeVirus,
		h_last;

	int m_GameTPS;

	int
		i_first, 
		m_StratTeam, 
		m_SiegeCounter, 
		m_AssaultCounter, 
		m_TimeCount, 
		m_CPUReinforcementTime, 
		m_HumanReinforcementTime, 
		m_CPUTeamNumber, 
		m_TurnCounter, 
		m_NumHumans, 
		m_NumCPUScavs, 
		m_TurretAISkill,
		m_NonTurretAISkill,
		m_CPUTurretAISkill, 
		m_CPUNonTurretAISkill,
		m_HumanForce, 
		m_CPUForce, 
		m_CPUTeamRace, 
		m_HumanTeamRace, 
		m_FirstAIPSwitchTime,
		m_CPUCommBunkerCount,
		m_LastCPUPlan,
		m_DropshipDelay,

		m_IntroMessageTurn = 0, // 10 * m_GameTPS;
		m_TVExplosiveMsgTurn = 0, // 1175 * m_GameTPS
		m_ZEExplosiveMsgTurn = 0, // 1184 * m_GameTPS
		m_TVTeamChatMsgTurn = 0, // 1190 * m_GameTPS
		m_FlashbangSpawnTurn = 0, // 1199 * m_GameTPS
		m_RckSlideSpawnTurn = 0, // 1200 * m_GameTPS
		m_SecondObjectiveTurn = 0, // 1230 * m_GameTPS
		m_TVRockFinishThemMsgTurn = 0, // 1800.5 * m_GameTPS
		m_ZEMiscalculatedMsgTurn = 0, // 1809.5 * m_GameTPS
		m_TVChangeOfEscapeMsgTurn = 0, // 1815 * m_GameTPS
		m_ZEValiumMsgTurn = 0, // 1820 * m_GameTPS
		m_TVNothingToWorryAboutMsgTurn = 0, // 1825 * m_GameTPS
		m_TVSecondBaseSurpriseMsgTurn = 0, // 1830 * m_GameTPS
		i_last;
};

#endif
