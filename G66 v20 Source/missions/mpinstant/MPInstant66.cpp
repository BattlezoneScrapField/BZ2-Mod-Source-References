//
//	Multiplayer Instant Action
//	Modified by "Natty Bumppo" August, 2004
//  Version 2.0, build 19
//	Original source code provided by Pandemic Studios.
//
//  Summary of Version 2.0 Modifications:
//  - Updated to synchronize with BZ2 1.3 BETA
//  - Build minimum Set Pieces on Easy
//	- Add G66 "Insane" Difficulty Level
//  - Add ivar36 to toggle geysers
//  - Remove internal config panel display
//  - Revise G66 ivar handling
//  - Add constants for ivar values
//  - Eliminate ivar40 Earthquake Switch
//  - Add array for random numbers
//  - Track human extractors and towers
//  - Dispatch units to attack specific targets at AIP switch
//  - After siege or assault, switch to random early game AIP
//  - Support ivar38 for initial early game AIP selection
//  - Drop blitz AIP
//  - Bias AIP selection according to difficulty level
//  - Simplify attack path selection
//  - Revise IsOdf usage per BZ2 v13b43 per NM
//  - Revise support unit assignment
//  - Revise patrol array for patrol switching
//  - Add randomized scrap pools and fields
//  - Add randomized jak herds (jakherd#)
//  - Revise service unit assignment
//  - Substitute custom recyclers for computer team
//  - Revise subversion unit handling
//  - Add subverted units to subversion array
//  - Add randomized mine fields
//  - Add computer team advanced weapons option
//  - Add randomized rhino placement (rhinoherd#)
//  - Add have_train to ISDF late game conditions
//  - Create IsOdfFormat and IsOdfTypeFormat routines
//  - Add periodic surprise attacks
//  - Add anti-assault surprise attacks
//  - Add anti-assault, siege, endgame contradiction attacks
//  - Queue units to be deleted for removal in Execute routine
//  - Add Starburst weapon upgrade for Maulers
//  - Place Fury and Rocket Pod set pieces on patrol 
//  - Add startup jammer placement
//  - Add crate drops
//  - Client must wait for host to fill Random Numbers array
//  - Count to 10 before starting so clients get Random Numbers
//  - Clients write startup log messages even if joining late
//	- Add ivars to turn off random startup objects
//  - Build spare constructor, scav, and service at end-game AIP switch
//  - Add "Coup de Gras" AIP, switch when human recycler destroyed
//  - Dispatch Attila groups to attack Base unit instead of path
//  - Break assault groups at human base
//  - Enable earthquakes, start geysers, damage key buildings
//  - Add upgrades for revised weapons
//  - If human team does not have armory, give revised weapons
//  - Add game_state indicator to replace AIP switches
//  - Revise AIP switch logic to include middle game AIP files
//  - Add secondary assault counter for TRT's and Maulers
//  - Add support for nine surprise points
//  - Reinstate ivar45, Advanced CPU Weapons
//  - Use insane weapons only on Insane level and ivar45 On
//  - Add ivar50 to switch Surprise Attacks On/Off
//  - Add ivar51 to switch Rogue Attacks On/Off
//  - Add Fury to contradiction attacks at Insane level
//  - Destroy sniped scouts that might have Fountain
//  - Add support for 1.6 uber gun set pieces
//
//  Summary of Patch 1.5 Modifications:
//  - AttackPathChoice Bug Fix
//  - Patrol Unit Overproduction Fix
//  - Surplus Unit Overproduction Fix
//  - Reduce Service Unit Limit
//
//  Summary of Patch 1.4 Modifications:
//  - Add BS-er's RaceOdf and IsType Functions
//  - Scavenger Production Limitation
//  - Improved Snipe Handling
//  - change ivar63 to ivar56
//
//  Summary of Modifications:
//  - Display options interface panels
//  - Get options interface settings
//  - Add human team unit skill progression
//  - Expanded unit weapon load-outs in AddObject
//  - Send units to Patrol paths
//  - Send lead units to attack paths
//  - Build support units to Follow lead units
//  - Build service units to Follow lead units
//  - Build Fury and attack if ISDF Bomber is built
//  - Dispatch Bomber at varying intervals
//  - Track units built during siege and dispatch after Siege is over
//  - Set leader units to patrol base during siege, dispatch after
//  - Set surplus units to patrol base during siege, dispatch after
//  - Track and dispatch surplus combat units
//  - Enable reinforcements at regular intervals
//  - Utilize all three numbered AIP files
//  - Add Blitz and Endgame AIP files
//  - Expand assault counter to include assault tanks, walkers
//  - Expand start-up set piece units
//  - Reset have-armory if armory is destroyed
//  - Add Subvert assault group
//  - Decrease Siege sensitivity
//  - Revise scrap boost interval algorithm
//  - Add Pace Acceleration
//  - Add Difficulty Modifier Option
//  

#include "..\shared\SubMission.h"

#include <string.h>
#include <time.h>
#include "..\Shared\Taunts.h"

#include "nblogspt.h"

// G66 DLL Version
const char *G66DLLVersion = "2.0.19.08014";

//### BZ2 1.3 BETA:
// Distance from enemy recycler for enemies to be parked for siege
// mode to be triggered.
const float kfSIEGE_DISTANCE = 250.0f;
const int kiSIEGE_TIME = 45 * 10;		// 45 seconds, 10 AI ticks per second

/* InstantMission */
typedef unsigned long DWORD;
const int MAX_GOODIES=40;
//#define TEST_INSTANT 1


//const int myForce = 1;  //strat team size
//const int compForce = 2;  //computer team size
const int difficulty = 2;

#ifdef _DEBUG
FILE *logfpout=NULL;
static void OpenLogfile(void)
{
	if(logfpout==NULL)
		logfpout=fopen("c:\\mpinstant66.txt","w");
}
#endif

// scav limit controls
const int MaxCPUScavs=15;	//###Patch1.4 - scav limitation
const int MinCPUScavs=8;	//###Patch1.4 - scav limitation

//new constants
const int GS_START = 0;			//###Version2.0
const int GS_EARLY_GAME = 1;	//###Version2.0
const int GS_MIDDLE_GAME = 2;	//###Version2.0
const int GS_LATE_GAME = 3;		//###Version2.0
const int GS_SIEGE = 4;			//###Version2.0
const int GS_ASSAULT = 5;		//###Version2.0
const int GS_END_GAME = 6;		//###Version2.0
const int GS_COUP_DEGRAS = 7;	//###Version2.0

const int CFG_ON = 0;			//###Version2.0
const int CFG_OFF = 1;			//###Version2.0
const int CFG_LOW = 1;			//###Version2.0
const int CFG_NORMAL = 2;		//###Version2.0
const int CFG_HIGH = 3;			//###Version2.0
const int CFG_INSANE = 4;		//###Version2.0
const int SIDE_SCION = 1;		//###Version2.0
const int SIDE_ISDF = 2;		//###Version2.0

const int MAX_RDMNUMS = 10;			//###Version2.0
const int MAX_SCRAPPOOLS = 9;		//###Version2.0
const int MAX_SCRAPFLDS = 16;		//###Version2.0
const int MAX_MINEFLDS = 9;			//###Version2.0
const int MAX_JAKHERDS = 9;			//###Version2.0
const int MAX_RHINOHERDS = 9;		//###Version2.0
const int MAX_JAMMERS = 9;			//###Version2.0
const int MAX_GEYSERS = 9;			//###Version2.0
const int MAX_SURPRISE = 9;			//###Version2.0

const int MAX_PATROL_UNITS = 16;
const int MAX_LEAD_UNITS = 16;
const int MAX_SURPLUS_UNITS = 32;
const int MAX_SERVICE_UNITS = 16;	//###Patch1.5
const int MAX_SUPPORT_UNITS = 48;
const int MAX_HUMAN_UNITS = 64;
const int MAX_HT_EXTRS = 8;			//###Version2.0
const int MAX_HT_GUNTWRS = 16;		//###Version2.0
const int MAX_DELETE_UNITS = 8;		//###Version2.0

const int UPGRADE_NEVER = 0;
const int UPGRADE_SELDOM = 3;		//5 - ###Patch1.3
const int UPGRADE_OFTEN = 5;		//7 - ###Patch1.3
const int UPGRADE_FREQUENT = 7;		//9 - ###Patch1.3
const int UPGRADE_ALWAYS = 99;

const int MAX_ATTACK_PATH = 9;		//###Version2.0
const int MAX_MBT_PATH = 9;			//###Version2.0
const int MAX_PATROL_PATH = 9;		//###Version2.0
const int PATROL_ATTACK = 99;		//###Version2.0

const int LEADER_IDLE = 0;			//###Version2.0
const int LEADER_HOLDING = 1;		//###Version2.0
const int LEADER_ATTACKING = 2;		//###Version2.0
const int LEADER_PATROLING = 3;		//###Version2.0

//action intervals in tenths of seconds
const int ARRAY_CLEANUP = 7919;		//9000 - ###Version2.0
const int PATROL_SWITCH = 6607;		//6600 - ###Version2.0
const int SUBVERT_CHECK = 131;		//130 - ###Version2.0
const int BASE_PATROL_INT = 137;
const int PATROL_INT_STEP = 41;		//40
const int BASE_BOMBER_INT = 4;
const int BASE_FURY_INT = 3;
const int BASE_LEADER_INT = 1341;	//671 - ###Version2.0
const int LEADER_INT_STEP = 223;	//220
const int BASE_NOLEAD_INT = 93;
const int NOLEAD_INT_STEP = 23;		//23
const int BASE_SURPLUS_INT = 229;
const int SURPLUS_INT_STEP = 61;	//60
const int BASE_SERVICE_INT = 139;	//131
const int SERVICE_INT_STEP = 23;	//20
const int BASE_SURPRISE_INT = 5437;
const int SURPRISE_INT_STEP = 1249;	//1241
const int BASE_CONTRA_INT = 1129;	//1131
const int CONTRA_INT_STEP = 311;
const int ASSEMBLY_INT = 67;		//###Version2.0
const int ASSAULT_BREAK_INT = 29;	//###Version2.0

//SelectTarget types:
const int GET_ANY = 0;
const int GET_BASE = 1;
const int GET_TOWER = 2;
const int GET_EXTR = 3;

//constants for IsOdfFormat and IsOdfTypeFormat
const int GET_CFG = 0;
const int GET_NAME = 1;
const int GET_GCFG = 2;

//additional constants for overloaded IsOdf
const int GET_TYPE = 3;
const int GET_CLASS = 4;

//new global variables
bool bWriteLog=false;
bool bColorsDone;
bool bImHosting;
bool bClientReady;
bool bSurpriseDone;
bool bPatrolCntDone;
bool bAttackCntDone;
bool bMBTCntDone;

Handle hSubverter=NULL;	//###Version2.0

int *iSurplusptr;
int *iHTExtrptr;		//###Version2.0
int *iHTGTptr;			//###Version2.0
int *iDeleteptr;		//###Version2.0
int (*iPatrolptr)[2];	//###Version2.0
int (*iLeadptr)[2];
int (*iServiceptr)[2];
int (*iSupportptr)[2];
int (*iHumanptr)[3];

time_t ltime;	//###Version2.0
DWORD dwTime;	//###Version2.0

enum AIPType {
	AIPType0=0,
	AIPType1,
	AIPType2,
	AIPType3,
	AIPType4,
	AIPTypeA,
	AIPTypeC,	//Coup de Gras ###Version2.0
	AIPTypeE,	//Endgame
	AIPTypeL,
	AIPTypeS,
	AIPTypeX,	//Middle Game ###Version2.0
	AIPTypeY,	//Middle Game ###Version2.0
	MAX_AIP_TYPE,
};
const char *AIPTypeExtensions="01234acelsxy"; // AIPType above is offset in this string table

char DefaultScrapPool[9];		//###Version2.0
char CustomAIPNameBase[256];
static char TempODFName[64];	//###Patch1.4 for RaceOdf function
bool CheckedSVar3=false;
bool UseCustomAIPs;

class instantMission : public SubMission {
public:
	instantMission(void)
	{
		b_count = &b_last - &b_first - 1;
		b_array = &b_first + 1;

		f_count = &f_last - &f_first - 1;
		f_array = &f_first + 1;

		h_count = &h_last - &h_first - 1;
		h_array = &h_first + 1;

		i_count = &i_last - &i_first - 1;
		i_array = &i_first + 1;
	}
//	~instantMission();

	// Based on player races and type, set AIPlan
	void SetCPUAIPlan(const int iCPUSide,const int iHumanSide,AIPType Type);

	// And set up extra race-specific vehicles at pathpoints in the map.
	void SetupExtraVehicles(void);

	//### BZ2 1.3 BETA:
	// Builds a starting vehicle on the specified team with either ODF1
	// (preferred, if found) or ODF2 as its name, modified by the
	// race. Sets group, if specified. Returns the handle
	Handle BuildStartingVehicle(int Team, int Race, char *ODF1, char *ODF2, char *Where, int aGrp = -1);

	virtual void AddObject(Handle h,bool IsStartingVehicles);
	virtual void DeleteObject(Handle h);
	virtual void Setup(void);
	virtual void CreateObjectives();
	virtual void TestObjectives();
	virtual void Execute(bool *TeamIsSetUp, Handle *RecyclerHandles);
	virtual void DoGenericStrategy(bool *TeamIsSetUp, Handle *RecyclerHandles);
	virtual EjectKillRetCodes PlayerEjected(void);
	virtual EjectKillRetCodes PlayerKilled(int KillersHandle);

	//char* RaceOdf(char Race, char* EndString);	//###Patch1.4
	//bool IsType (Handle h, char* EndString);		//###Patch1.4
	bool IsOdfFormat(Handle h, char* OdfString, int Format);		//###Version2.0
	bool IsOdfTypeFormat(Handle h, char* EndString, int Format);	//###Version2.0
	void AddSurplusUnit(Handle h);					//###Version2.0
	void QueueDeleteUnit(Handle h);					//###Version2.0
	bool IsPatrolUnit(Handle h);					//###Version2.0
	bool IsSupportUnit(Handle h);					//###Version2.0
	bool IsLeaderUnit(Handle h);					//###Version2.0
	bool IsSkillUnit(Handle h);						//###Version2.0
	int GetNextRdmNum(int iOffset);					//###Version2.0
	Handle SelectTarget(int TargetType);			//###Version2.0
	void ServiceNearestLeader(int *iServiceptrX);
	void AssignSupportUnit(Handle hLeader);			//###Version2.0
	void AssignServiceUnit(Handle hLeader);			//###Version2.0
	void DispatchSupportUnits(int TargetType);		//###Version2.0
	void DispatchLeaderUnits(int TargetType);		//###Version2.0
	void AssembleUnits();							//###Version2.0
	void AssaultDispatch();							//###Version2.0
	void AssaultBreak();							//###Version2.0
	void DispatchSurprise();						//###Version2.0
	void DispatchContradiction();					//###Version2.0
	void DispatchService();							//###Version2.0
	void DispatchSurplus(int TargetType);			//###Version2.0
	void DispatchPatrols();							//###Version2.0
	void SwitchPatrols();							//###Version2.0
	void CheckSubversion();							//###Version2.0
	void ArrayCleanup();							//###Version2.0
	void SelectEarlyAIP(int iEarlyAIP);				//###Version2.0
	void SprinkleScrap(char *PoolPoint, int iModulus, int iBaseCnt);	//###Version2.0
	void SprinkleScrap2(char *PoolPoint, int iScrapCnt);				//###Version2.0
	void ScatterMines(char *MinePoint, int iModulus, int iBaseCnt);		//###Version2.0
	void ScatterJaks(char *HerdPoint, int iModulus, int iBaseCnt);		//###Version2.0
	void ScatterRhinos(char *HerdPoint, int iModulus, int iBaseCnt);	//###Version2.0
	void DoEarthquakes();							//###Version2.0
	void CrateDrops();								//###Version2.0
	void RespawnCPUVehicles();						//###Version2.0
	void LogOdfName(Handle h);

private:
	// bools
	bool
		b_first,
		start_done,
		inspect_bunker,
		second_objective,
		picking_up[MAX_GOODIES],
		captured[MAX_GOODIES],
		siege_on,
		anti_assault,
		late_game,
		have_armory,
		SetFirstAIP,
		bIraqiMode,
		bPastAIP0,		//true when they've built a recyler building, or we get bored, ### BZ2 1.3 BETA
		bOnlyAIP0,		//ivar27, ### BZ2 1.3 BETA
		bSkillProgression,
		bSetPieces,
		bSubvertGrp,
		have_service,
		have_tech,		//###Version2.0
		have_antenna,	//###Version2.0
		have_train,		//###Version2.0
		have_bbay,		//###Version2.0
		HT_have_armory,	//###Version2.0
		bHTRecyPlaced,	//###Version2.0
		bHostIsReady,	//###Version2.0
		bMBTAttack,		//###Version2.0
		b_last;

	// floats
	float
		f_first,
		f,
		fSiegeDistance,
		f_last;

	// handles
	Handle
		h_first,
		h,
		obj1,
		bunker,
		bunker2,
		player,
		foe1,
		foe2,
		foe3,
		walker,
		tug,
		recycler,
		enemy_recycler,
		powerup1,
		powerup2,
		powerup3,
		powerup4,
		hSetFury1,		//###Version2.0
		hSetFury2,		//###Version2.0
		hSetFury3,		//###Version2.0
		hSetFury4,		//###Version2.0
		hSetFuryTank1,	//###Version2.0
		hSetFuryTank2,	//###Version2.0
		hSetFuryTank3,	//###Version2.0
		hSetFuryTank4,	//###Version2.0
		hSetFuryTank5,	//###Version2.0
		hSetFuryTank6,	//###Version2.0
		hRefTurret1,	//###Version2.0
		hRefTurret2,	//###Version2.0
		hRefTurret3,	//###Version2.0
		hFurySpawn,		//###Version2.0
		hBomber,
		hPNav,			//###Version2.0
		hTechCtr,		//###Version2.0
		goodies[MAX_GOODIES],
		tuglist[MAX_GOODIES],  // keep track of tugs
		holding[MAX_GOODIES],
		CPUScavList[MaxCPUScavs],	//###Patch1.4 - scav limitation
		hSurplusUnit[MAX_SURPLUS_UNITS+1],
		hHTExtr[MAX_HT_EXTRS+1],			//###Version2.0
		hHTGunTwr[MAX_HT_GUNTWRS+1],		//###Version2.0
		hDeleteUnit[MAX_DELETE_UNITS+1],	//###Version2.0
		hPatrolUnit[MAX_PATROL_UNITS+1][2],	//###Version2.0
		hLeadUnit[MAX_LEAD_UNITS+1][2],
		hServiceUnit[MAX_SERVICE_UNITS+1][2],
		hSupportUnit[MAX_SUPPORT_UNITS+1][2],
		hHumanUnit[MAX_HUMAN_UNITS+1][3],
		h_last;

	// integers
	int
		i_first,
		strat_team,
		i,
		siege_counter,
		assault_counter,
		next_wave,
		next_spawn,
		time_count,
		post_bunker,
		enemy_reinforcement_time,
		friend_reinforcement_time,
		end_counter,
		comp_team,
		powerup_counter,
		turn_counter,
		myGoal,
		mySide,
		HumanSide,
		NumHumans,
		difficulty,
		NumCPUScavs,		//###Patch1.4 - scav limitation
		TurretAISkill,		// ivar17
		NonTurretAISkill,	// ivar18
		CPUTurretAISkill,	// ivar21
		CPUNonTurretAISkill, // ivar22
		myForce,
		compForce,
		CPUTeamRace,
		StratTeamRace,
		FirstAIPSwitchTime, // ivar26, ### BZ2 1.3 BETA
		iGameState,			//###Version2.0
		iAAThreshold,
		iAAThreshold2,		//###Version2.0
		iBaseBomberInterval,
		iBomberAttackInterval,
		iEQInterval,
		iEQStatus,
		iLeaderInterval,
		iPatrolInterval,
		iSurplusInterval,
		iSurpriseInterval,	//###Version2.0
		iContraInterval,	//###Version2.0
		iServiceInterval,
		iScionReinforcementAdj,
		iUpgradeModulus,
		iSiegeDelay,
		iSBinterval,		//###Patch1.3
		G66DifficultyLvl,	// ivar30
		G66HTCombatSkill,	// ivar31
		G66HTNonCmbtSkill,	// ivar32
		G66HTStartForce,	// ivar33
		G66HTCmbtSkillPrg,	// ivar34
		G66HTCrateDrops,	// ivar35
		G66Geysers,			// ivar36 ###Version2.0
		G66EarlyAIP,		// ivar38
		G66Quakes,			// ivar39
		G66CPUCombatSkill,	// ivar41
		G66CPUNonCmbtSkill, // ivar42
		G66CPUStartForce,	// ivar43
		G66CPUScrapBoost,	// ivar44
		G66CPUAdvWeapons,	// ivar45
		G66CPUMineFields,	// ivar46
		G66RdmScrapPools,	// ivar47
		G66RdmScrapFields,	// ivar48
		G66RdmFauna,		// ivar49
		G66Surprises,		// ivar50
		G66RogueAttack,		// ivar51
		iMaxSurprise,		//###Version2.0
		iMaxPatrol,			//###Version2.0
		iMaxAttacks,		//###Version2.0
		iMaxMBTAttacks,		//###Version2.0
		iCrateDrop,			//###Version2.0
		iStartWaitCnt,		//###Version2.0
		assault_counter2,	//###Version2.0
		extractor_count,	//###Version2,0
		G66RandomNum[MAX_RDMNUMS],	//###Version2.0
		i_last;
};

// Sees if this is a recycler ODF, and returns the race ('a'..'z') if
// true. Returns 0 if not a recycler.
static int IsRecyclerODF(Handle h)
{
	char ODFName[32];
	memset(ODFName,0,sizeof(ODFName)); // Do this *before*every* call like this
	if (IsOdf(h,ODFName)) {
		// unit exists. Check skipping race name, and any suffix
		if (strnicmp(ODFName+1,"vrecy",5) == 0)
			return int(ODFName[0]);
	}
	// fallback: not a recycler.
	return false;
}


//### BZ2 1.3 BETA:
// Builds a starting vehicle on the specified team with either ODF1
// (preferred, if found) or ODF2 as its name, modified by the
// race. Sets group, if specified. Returns the handle
Handle instantMission::BuildStartingVehicle(int aTeam, int aRace, char *ODF1, char *ODF2, char *Where, int aGrp)
{
	char TempODF[32];
	memset(TempODF,0,sizeof(TempODF));

	strncpy(TempODF,ODF1,sizeof(TempODF)-1);
	TempODF[0] = (char)aRace;
	if(!IsOdf(hFILEEXISTS_TEST,TempODF)) { // fallback to ODF2
		memset(TempODF,0,sizeof(TempODF));
		strncpy(TempODF,ODF2,sizeof(TempODF)-1);
		TempODF[0] = (char)aRace;
	}

	Handle h = BuildObject(TempODF,aTeam,Where);
	if((h != 0) && (aGrp >= 0))
		SetGroup(h,aGrp);
	return h;
}


//### BZ2 1.3 BETA:
// And set up extra race-specific vehicles at pathpoints in the map.
void instantMission::SetupExtraVehicles(void)
{
	int pathCount;
	char **pathNames;
	GetAiPaths(pathCount, pathNames);

	char cCPUTeamRace = (char) CPUTeamRace;
	char cHumanTeamRace = (char) StratTeamRace;
	size_t len;

	NumCPUScavs=0; // Nothing in this list now.

	for (int i = 0; i < pathCount; ++i) {
		char *Label = pathNames[i];
		if(strncmp(Label,"mpi",3)==0) {
			// Starts with MPI. Process it.

			const int MaxODFLen=32;
			char ODF1[MaxODFLen];
			char ODF2[MaxODFLen];

			// Prezap full string contents so we don't have to null-term later
			memset(ODF1,0,sizeof(ODF1));
			memset(ODF2,0,sizeof(ODF2));

			char *pUnderscore = strchr(Label,'_');
			if(pUnderscore == NULL)
				continue; // Misformat! No _ found! Bail!

			char *pUnderscore2 = strchr(pUnderscore+1,'_');
			if(pUnderscore2 == NULL) {
				// Only 1 underscore in the name, e.g. (mpic#_ivturr). Copy
				// everything after it to the first name.
				strncpy(ODF1,pUnderscore+1,sizeof(ODF1) - 1);
			}
			else {
				// 2 underscores in the name, e.g. (mpic#_ivturr_fvturr). Copy
				// everything between them to ODF1, rest to ODF2.
				size_t len = (pUnderscore2 - pUnderscore) - 1;
				if(len > (sizeof(ODF1) - 1))		//was ODF2
					len = (sizeof(ODF1) - 1);		//was ODF2
				strncpy(ODF1,pUnderscore+1,len);
				strncpy(ODF2,pUnderscore2+1,sizeof(ODF2) - 1);
			}

			len = strlen(ODF1);
			if((len > 0) && (ODF1[len-1] == '_'))
				ODF1[len-1] = '\0';
			len = strlen(ODF2);
			if((len > 0) && (ODF2[len-1] == '_'))
				ODF2[len-1] = '\0';

			// For the CPU?
			if(strncmp(Label,"mpic",4)==0) {
				if(ODF1[0] == cCPUTeamRace)
					BuildObject(ODF1,comp_team,Label);
				if(ODF2[0] == cCPUTeamRace)
					BuildObject(ODF2,comp_team,Label);
			}
			else if(strncmp(Label,"mpiC",4)==0) {
				if(ODF1[0]) {
					ODF1[0]= cCPUTeamRace;
					BuildObject(ODF1,comp_team,Label);
				}
				if(ODF2[0]) {
					ODF2[0] = cCPUTeamRace;
					BuildObject(ODF2,comp_team,Label);
				}
			}
			else if(strncmp(Label,"mpih",4)==0) { // For the human side
				Handle h;
				if(ODF1[0] == cHumanTeamRace) {
					h=BuildObject(ODF1,strat_team,Label);
					SetGroup(h,5);	//was 4, NB
				}

				if(ODF2[0] == cHumanTeamRace) {
					h=BuildObject(ODF2,strat_team,Label);
					SetGroup(h,5);	//was 4, NB
				}
			}
			else if(strncmp(Label,"mpiH",4)==0) { // For the human side
				Handle h;
				if(ODF1[0]) {
					ODF1[0] = cHumanTeamRace;
					h=BuildObject(ODF1,strat_team,Label);
					SetGroup(h,5);	//was 4, NB
				}

				if(ODF2[0]) {
					ODF2[0] = cHumanTeamRace;
					h=BuildObject(ODF2,strat_team,Label);
					SetGroup(h,5);	//was 4, NB
				}
			}
		}
	}
}


void instantMission::SetCPUAIPlan(const int iCPUSide,const int iHumanSide,AIPType Type)
{
	if(!CheckedSVar3) {
		CheckedSVar3=true;
		const char *Contents=GetVarItemStr("network.session.svar3");
		if(Contents[0]== '\0') 
			//UseCustomAIPs=false;
			//strncpy(CustomAIPNameBase,"stock13_",sizeof(CustomAIPNameBase)-1);
			strncpy(CustomAIPNameBase,"gaips66",sizeof(CustomAIPNameBase)-1);
		else {
			//UseCustomAIPs=true;
			//strncpy(CustomAIPNameBase,Contents,254);
			strncpy(CustomAIPNameBase,Contents,sizeof(CustomAIPNameBase)-1);
		}
	}

	if((Type<0) || (Type>=MAX_AIP_TYPE))
		Type=AIPType1;		//###Version2.0
		//Type=AIPType3;	// Default

	//### BZ2 1.3 BETA:
	// Do only plan 0 if requested.
	if((bOnlyAIP0) && (Type != AIPType0))
		return;

	char AIPFile[512];
	unsigned long EOS; // End of string

	// Prezap contents of string, so that we can safely append
	// characters w/o worrying about having to re-terminate
	memset(AIPFile,0x00,512);

	// UseCustomAIPs
	strcpy(AIPFile,CustomAIPNameBase);

	EOS=strlen(AIPFile);
	// First extension char: cpu's race
	AIPFile[EOS]=CPUTeamRace;

	// Second extension char: human's race.
	AIPFile[EOS+1]=StratTeamRace;

	AIPFile[EOS+2]=AIPTypeExtensions[Type];

	// Always tack on file extension
	strcat(AIPFile,".aip");
	SetPlan(AIPFile,comp_team);

	if(SetFirstAIP)
		DoTaunt(TAUNTS_Random);
	SetFirstAIP=true;
}


void instantMission::Setup(void)
{
	/* Here's where you set the values at the start. */

	int iX;

	int *iPatrolptrX;
	int *iLeadptrX;
	int *iServiceptrX;
	int *iSupportptrX;
	int *iHumanptrX;

#if defined	LOGFILE
	bWriteLog=true;
	TIMEPRINT;
	TRACE1(" G66 DLL Version: %s\n\n", G66DLLVersion);
	TRACE1(" Initializing variables for %s-mode:\n", (ImServer() ? "Server" : "Client"));
#endif


	static bool DidInit=false;

	//###Version2.0
	bClientReady=false;
	if((ImServer()) || (!IsNetworkOn())) {
		bImHosting = true;
	}
	else {
		bImHosting = false;
	}

	if(!DidInit) {
		TurretAISkill=GetVarItemInt("network.session.ivar17");
		TurretAISkill = clamp(TurretAISkill,0,3);

		NonTurretAISkill=GetVarItemInt("network.session.ivar18");
		NonTurretAISkill = clamp(NonTurretAISkill, 0, 3);

		CPUTurretAISkill=GetVarItemInt("network.session.ivar21");
		CPUTurretAISkill = clamp(CPUTurretAISkill, 0, 3);

		CPUNonTurretAISkill=GetVarItemInt("network.session.ivar22");
		CPUNonTurretAISkill = clamp(CPUNonTurretAISkill, 0, 3);

		int StartingVehicles=GetVarItemInt("network.session.ivar7");
		bIraqiMode = (TurretAISkill == 3) && (NonTurretAISkill == 3) && 
			(CPUTurretAISkill == 0) && (CPUNonTurretAISkill == 0) && (StartingVehicles == 7);

		myForce=GetVarItemInt("network.session.ivar23");
		myForce = clamp(myForce, 0, 3);

		compForce=GetVarItemInt("network.session.ivar24");
		compForce = clamp(compForce, 0, 3);

		//### BZ2 1.3 BETA:
		FirstAIPSwitchTime = GetVarItemInt("network.session.ivar26");
		if(FirstAIPSwitchTime == 0)
			FirstAIPSwitchTime = 180;
		if(FirstAIPSwitchTime > 0)
			FirstAIPSwitchTime *= 10; // convert from seconds to sim ticks

		//### BZ2 1.3 BETA:
		bOnlyAIP0 = GetVarItemInt("network.session.ivar27") != 0; 

		// G66 variables  ###Version2.0
		G66DifficultyLvl = CFG_NORMAL;
		G66DifficultyLvl = GetVarItemInt("network.session.ivar30");
		if(G66DifficultyLvl<CFG_LOW)
			G66DifficultyLvl = CFG_LOW;
		else if(G66DifficultyLvl>CFG_INSANE)
			G66DifficultyLvl = CFG_INSANE;

		G66HTCombatSkill = CFG_NORMAL;
		G66HTCombatSkill = GetVarItemInt("network.session.ivar31");
		if(G66HTCombatSkill < CFG_LOW)
			G66HTCombatSkill = CFG_LOW;
		else if(G66HTCombatSkill > CFG_HIGH)
			G66HTCombatSkill = CFG_HIGH;

		G66HTNonCmbtSkill = CFG_HIGH;
		G66HTNonCmbtSkill = GetVarItemInt("network.session.ivar32");
		if(G66HTNonCmbtSkill < CFG_LOW)
			G66HTNonCmbtSkill = CFG_LOW;
		else if(G66HTNonCmbtSkill > CFG_HIGH)
			G66HTNonCmbtSkill = CFG_HIGH;

		G66HTStartForce = CFG_NORMAL;
		G66HTStartForce = GetVarItemInt("network.session.ivar33");
		if(G66HTStartForce < CFG_LOW)
			G66HTStartForce = CFG_LOW;
		else if(G66HTStartForce > CFG_HIGH)
			G66HTStartForce = CFG_HIGH;

		G66HTCmbtSkillPrg = CFG_ON;
		G66HTCmbtSkillPrg = GetVarItemInt("network.session.ivar34");
		if(G66HTCmbtSkillPrg < CFG_ON)
			G66HTCmbtSkillPrg = CFG_ON;
		else if(G66HTCmbtSkillPrg > CFG_OFF)
			G66HTCmbtSkillPrg = CFG_OFF;

		G66HTCrateDrops = CFG_ON;
		G66HTCrateDrops = GetVarItemInt("network.session.ivar35");
		if(G66HTCrateDrops < CFG_ON)
			G66HTCrateDrops = CFG_ON;
		else if(G66HTCrateDrops > CFG_OFF)
			G66HTCrateDrops = CFG_OFF;

		G66Geysers = CFG_ON;
		G66Geysers = GetVarItemInt("network.session.ivar36");
		if(G66Geysers < CFG_ON)
			G66Geysers = CFG_ON;
		else if(G66Geysers > CFG_OFF)
			G66Geysers = CFG_OFF;

		G66EarlyAIP = 0;
		G66EarlyAIP=GetVarItemInt("network.session.ivar38");
		if(G66EarlyAIP < 0)
			G66EarlyAIP = 0;
		else if(G66EarlyAIP > 4)
			G66EarlyAIP = 4;

		G66Quakes = CFG_OFF;
		G66Quakes=GetVarItemInt("network.session.ivar39");
		if(G66Quakes < CFG_ON)
			G66Quakes = CFG_ON;
		else if(G66Quakes > CFG_OFF)
			G66Quakes = CFG_OFF;

		G66CPUCombatSkill = CFG_NORMAL;
		G66CPUCombatSkill = GetVarItemInt("network.session.ivar41");
		if(G66CPUCombatSkill < CFG_LOW)
			G66CPUCombatSkill = CFG_LOW;
		else if(G66CPUCombatSkill > CFG_HIGH)
			G66CPUCombatSkill = CFG_HIGH;

		G66CPUNonCmbtSkill = CFG_HIGH;
		G66CPUNonCmbtSkill = GetVarItemInt("network.session.ivar42");
		if(G66CPUNonCmbtSkill < CFG_LOW)
			G66CPUNonCmbtSkill = CFG_LOW;
		else if(G66CPUNonCmbtSkill > CFG_HIGH)
			G66CPUNonCmbtSkill = CFG_HIGH;

		G66CPUStartForce = CFG_NORMAL;
		G66CPUStartForce = GetVarItemInt("network.session.ivar43");
		if(G66CPUStartForce < CFG_LOW)
			G66CPUStartForce = CFG_LOW;
		else if(G66CPUStartForce > CFG_HIGH)
			G66CPUStartForce = CFG_HIGH;

		G66CPUScrapBoost = CFG_NORMAL;
		G66CPUScrapBoost = GetVarItemInt("network.session.ivar44");
		if(G66CPUScrapBoost < CFG_LOW)
			G66CPUScrapBoost = CFG_LOW;
		else if(G66CPUScrapBoost > CFG_HIGH)
			G66CPUScrapBoost = CFG_HIGH;

		G66CPUAdvWeapons = CFG_OFF;
		G66CPUAdvWeapons=GetVarItemInt("network.session.ivar45");
		if(G66CPUAdvWeapons < CFG_ON)
			G66CPUAdvWeapons = CFG_ON;
		else if(G66CPUAdvWeapons > CFG_OFF)
			G66CPUAdvWeapons = CFG_OFF;

		G66CPUMineFields = CFG_OFF;
		G66CPUMineFields = GetVarItemInt("network.session.ivar46");
		if(G66CPUMineFields < CFG_ON)
			G66CPUMineFields = CFG_ON;
		else if(G66CPUMineFields > CFG_OFF)
			G66CPUMineFields = CFG_OFF;

		G66RdmScrapPools = CFG_OFF;
		G66RdmScrapPools = GetVarItemInt("network.session.ivar47");
		if(G66RdmScrapPools < CFG_ON)
			G66RdmScrapPools = CFG_ON;
		else if(G66RdmScrapPools > CFG_OFF)
			G66RdmScrapPools = CFG_OFF;

		G66RdmScrapFields = CFG_OFF;
		G66RdmScrapFields = GetVarItemInt("network.session.ivar48");
		if(G66RdmScrapFields < CFG_ON)
			G66RdmScrapFields = CFG_ON;
		else if(G66RdmScrapFields > CFG_OFF)
			G66RdmScrapFields = CFG_OFF;

		G66RdmFauna = CFG_OFF;
		G66RdmFauna = GetVarItemInt("network.session.ivar49");
		if(G66RdmFauna < CFG_ON)
			G66RdmFauna = CFG_ON;
		else if(G66RdmFauna > CFG_OFF)
			G66RdmFauna = CFG_OFF;

		G66Surprises = CFG_OFF;
		G66Surprises = GetVarItemInt("network.session.ivar50");
		if(G66Surprises < CFG_ON)
			G66Surprises = CFG_ON;
		else if(G66Surprises > CFG_OFF)
			G66Surprises = CFG_OFF;

		G66RogueAttack = CFG_OFF;
		G66RogueAttack = GetVarItemInt("network.session.ivar51");
		if(G66RogueAttack < CFG_ON)
			G66RogueAttack = CFG_ON;
		else if(G66RogueAttack > CFG_OFF)
			G66RogueAttack = CFG_OFF;

		//###Version2.0
		const char *VarScrapPool = GetVarItemStr("network.session.svar21");
		if(VarScrapPool[0] == '\0') 
			strncpy(DefaultScrapPool,"uepool01",9);
		else {
			strncpy(DefaultScrapPool,VarScrapPool,9);
		}
	}

	////////////////////////////////////////
	#if defined	LOGFILE
		TRACE("\nG66 MPI Options \n");
		TRACE1("  ivar30 - G66DifficultyLvl: %d\n", G66DifficultyLvl);
		TRACE("\nHuman Team Options \n");
		TRACE1("  ivar31 - G66HTCombatSkill: %d\n", G66HTCombatSkill);
		TRACE1("  ivar17 - TurretAISkill: %d\n", TurretAISkill);
		TRACE1("  ivar32 - G66HTNonCmbtSkill: %d\n", G66HTNonCmbtSkill);
		TRACE1("  ivar33 - G66HTStartForce: %d\n", G66HTStartForce);
		TRACE1("  ivar34 - G66HTCmbtSkillPrg: %s\n", (G66HTCmbtSkillPrg==0 ? "On" : "Off"));
		TRACE1("  ivar35 - G66HTCrateDrops: %s\n", (G66HTCrateDrops==0 ? "On" : "Off"));
		TRACE1("  ivar36 - G66Geysers: %s\n", (G66Geysers==0 ? "On" : "Off"));
		TRACE("\nCPU Team Options \n");
		TRACE1("  ivar41 - G66CPUCombatSkill: %d\n", G66CPUCombatSkill);
		TRACE1("  ivar21 - CPUTurretAISkill: %d\n", CPUTurretAISkill);
		TRACE1("  ivar42 - G66CPUNonCmbtSkill: %d\n", G66CPUNonCmbtSkill);
		TRACE1("  ivar43 - G66CPUStartForce: %d\n", G66CPUStartForce);
		TRACE1("  ivar44 - G66CPUScrapBoost: %d\n", G66CPUScrapBoost);
		TRACE1("  ivar45 - G66CPUAdvWeapons: %s\n", (G66CPUAdvWeapons==0 ? "On" : "Off"));
		TRACE1("  ivar46 - G66CPUMineFields: %s\n", (G66CPUMineFields==0 ? "On" : "Off"));
		TRACE1("  ivar50 - G66Surprises: %s\n", (G66Surprises==0 ? "On" : "Off"));
		TRACE1("  ivar51 - G66RogueAttack: %s\n", (G66RogueAttack==0 ? "On" : "Off"));
		TRACE("\nOther Options \n");
		TRACE1("  ivar38 - G66EarlyAIP: %d\n", G66EarlyAIP);
		TRACE1("  ivar39 - G66Quakes: %s\n", (G66Quakes==0 ? "On" : "Off"));
		TRACE1("  ivar47 - G66RdmScrapPools: %s\n", (G66RdmScrapPools==0 ? "On" : "Off"));
		TRACE1("  ivar48 - G66RdmScrapFields: %s\n", (G66RdmScrapFields==0 ? "On" : "Off"));
		TRACE1("  ivar49 - G66RdmFauna: %s\n", (G66RdmFauna==0 ? "On" : "Off"));
	#endif
	////////////////////////////////////////

	start_done=false;
	time_count=1;
	inspect_bunker=false;
	second_objective=false;
	post_bunker=1;

	bPastAIP0=false;	//### BZ2 1.3 BETA, NB

	//enemy_reinforcement_time=2000;
	//friend_reinforcement_time=2500;

	enemy_reinforcement_time = 24900; //override INF ivar21
	friend_reinforcement_time = 27300;  //override INF ivar22
	iScionReinforcementAdj = 6000;  //override INF ivar23

	end_counter=0;
	comp_team=6;
	strat_team=1;	//need this set here for set pieces
	//strat_team=0;  // the default [v13b42]
	obj1=(-1);

	turn_counter=0;

	siege_on=false;
	anti_assault=false;

	siege_counter=0;
	assault_counter=0;
	assault_counter2=0;
	extractor_count=0;

	late_game=false;
	have_armory=false;
	HT_have_armory=false;	//###Version2.0
	
	powerup1=NULL;
	powerup2=NULL;
	powerup3=NULL;
	powerup4=NULL;

	for (int temp=0;temp<40;temp++)
	{
		goodies[temp]=NULL;
		picking_up[temp]=false;
		captured[temp]=false;
		tuglist[temp]=NULL;
		holding[temp]=NULL;
	}

	//initialize custom variables
	bHostIsReady=false;
	bColorsDone=false;
	bHTRecyPlaced=false;
	bSubvertGrp=false;
	bSurpriseDone=false;
	bPatrolCntDone=false;
	bAttackCntDone=false;
	bMBTCntDone=false;
	bMBTAttack=false;

	iGameState = GS_EARLY_GAME;	//###Version2.0

	have_service=false;
	have_train=false;
	have_tech=false;
	have_antenna=false;
	have_bbay=false;
	
	iSiegeDelay=450;	//###Patch1.3
	iCrateDrop=1;		//###Version2.0
	iStartWaitCnt=0;	//###Version2.0

	iSurplusptr = hSurplusUnit;
	iHTExtrptr = hHTExtr;
	iHTGTptr = hHTGunTwr;
	iDeleteptr = hDeleteUnit;	//###Version2.0

	iPatrolptr = &hPatrolUnit[0];
	iLeadptr = &hLeadUnit[0];
	iServiceptr = &hServiceUnit[0];
	iSupportptr = &hSupportUnit[0];
	iHumanptr = &hHumanUnit[0];

	for (iX=0; iX<MAX_SURPLUS_UNITS; ++iX) {
		*(iSurplusptr + iX)=NULL;
	}
	for (iX=0; iX<MAX_HT_EXTRS; ++iX) {
		*(iHTExtrptr + iX)=NULL;
	}
	for (iX=0; iX<MAX_HT_GUNTWRS; ++iX) {
		*(iHTGTptr + iX)=NULL;
	}
	for (iX=0; iX<MAX_DELETE_UNITS; ++iX) {
		*(iDeleteptr + iX)=NULL;
	}

	for (iX=0; iX<MAX_PATROL_UNITS; ++iX) {
		iPatrolptrX = *(iPatrolptr + iX);
		*iPatrolptrX++=NULL;
		*iPatrolptrX=NULL;
	}
	for (iX=0; iX<MAX_LEAD_UNITS; ++iX) {
		iLeadptrX = *(iLeadptr + iX);
		*iLeadptrX++=NULL;
		*iLeadptrX=NULL;
	}
	for (iX=0; iX<MAX_SERVICE_UNITS; ++iX) {
		iServiceptrX = *(iServiceptr + iX);
		*iServiceptrX++=NULL;
		*iServiceptrX=NULL;
	}
	for (iX=0; iX<MAX_SUPPORT_UNITS; ++iX) {
		iSupportptrX = *(iSupportptr + iX);
		*iSupportptrX++=NULL;
		*iSupportptrX=NULL;
	}

	for (iX=0; iX<MAX_HUMAN_UNITS; ++iX) {
		iHumanptrX = *(iHumanptr + iX);
		*iHumanptrX++=NULL;
		*iHumanptrX++=NULL;
		*iHumanptrX=NULL;
	}

	//###Version2.0
	//if (G66DifficultyLvl>CFG_LOW) bSetPieces = true;
	bSetPieces = true;

	//reset the anti-assault threshold
	switch (G66DifficultyLvl) {
	case CFG_LOW:		iAAThreshold=3;		break;
	case CFG_NORMAL:	iAAThreshold=2;		break;
	case CFG_HIGH:		iAAThreshold=1;		break;
	case CFG_INSANE:	iAAThreshold=1;		break;
	default:			iAAThreshold=2;		break;
	}
	iAAThreshold2 = iAAThreshold + 1;	//###Version2.0
	
	#if defined	LOGFILE
		TRACE1("  iAAThreshold: %d\n", iAAThreshold);
	#endif

	//###Version2.0
	switch (G66DifficultyLvl) {
	case CFG_LOW:		iSBinterval = 125;	break;
	case CFG_NORMAL:	iSBinterval = 100;	break;
	case CFG_HIGH:		iSBinterval = 85;	break;
	case CFG_INSANE:	iSBinterval = 75;	break;
	default:			iSBinterval = 100;	break;
	}

	switch (G66DifficultyLvl) {
	case CFG_LOW:		iUpgradeModulus = UPGRADE_SELDOM;	break;
	case CFG_NORMAL:	iUpgradeModulus = UPGRADE_OFTEN;	break;
	case CFG_HIGH:		iUpgradeModulus = UPGRADE_FREQUENT;	break;
	case CFG_INSANE:	iUpgradeModulus = UPGRADE_FREQUENT;	break;
	default:			iUpgradeModulus = UPGRADE_OFTEN;	break;	//###Patch1.3
	}

	//set siege delay and distance
	switch (G66DifficultyLvl) {
	case CFG_LOW:		iSiegeDelay=550; fSiegeDistance=260.0f; break;  //300
	case CFG_NORMAL:	iSiegeDelay=400; fSiegeDistance=300.0f; break;  //320
	case CFG_HIGH:		iSiegeDelay=350; fSiegeDistance=320.0f; break;  //340
	case CFG_INSANE:	iSiegeDelay=325; fSiegeDistance=330.0f; break;
	default:			iSiegeDelay=400; fSiegeDistance=300.0f; break;  //320
	}

	hBomber=NULL;
	iBomberAttackInterval = BASE_BOMBER_INT * 2;

	iBaseBomberInterval = BASE_BOMBER_INT * ((CFG_INSANE+1) - G66DifficultyLvl);
	iLeaderInterval = BASE_LEADER_INT + (LEADER_INT_STEP * (CFG_INSANE - G66DifficultyLvl));
	iPatrolInterval = BASE_PATROL_INT + (PATROL_INT_STEP * (CFG_INSANE - G66DifficultyLvl));
	iServiceInterval = BASE_SERVICE_INT + (SERVICE_INT_STEP * (CFG_INSANE - G66DifficultyLvl));
	iSurplusInterval = BASE_SURPLUS_INT + (SURPLUS_INT_STEP * (CFG_INSANE - G66DifficultyLvl));
	iSurpriseInterval = (BASE_SURPRISE_INT*2) + (SURPRISE_INT_STEP * (CFG_INSANE - G66DifficultyLvl));
	
	bSkillProgression = false;
	if (G66HTCmbtSkillPrg==CFG_ON) bSkillProgression = true;

	myGoal=2;
	NumHumans=CountPlayers();
}


// Note: within this AddObject() function body, *NEVER* call
// RemoveObject(h), i.e. what was passed in. That *will* cause
// problems. If you must delete it, stash that Handle somewhere,
// and call RemoveObject next Execute() cycle.
void instantMission::AddObject(Handle h,bool IsStartingVehicles)
{

	Handle hTarget;
	Handle hDefender;
	Handle hX;

	int iX;
	
	int *iPatrolptrX;
	int *iLeadptrX;
	int *iServiceptrX;
	int *iSupportptrX;
	int *iHumanptrX;

	Vector vPosition;	//###Version2.0

	// Always grab the ODF name out, if possible. Makes life much easier in here.
	char ODFName[32];
	memset(ODFName,0,sizeof(ODFName)); // Do this *before*every* call like this
	if(IsOdf(h,ODFName)) {
		// Local varb is now setup... 
	}
	else {
		// Failed to get anything. Uhoh. Clear this so our strcmps will be
		// guaranteed to fail.
		memset(ODFName,0,sizeof(ODFName));
	}

	//Determine team settings based on human team recycler
	if (turn_counter == 0) {
		// monitor what objects get built by the mpstrat dll
		if (GetTeamNum(h) == 1) {

			// Is this the human's recycler? If so, note it.
			int HumanRecyRace=IsRecyclerODF(h);
			if(HumanRecyRace) {
				StratTeamRace=HumanRecyRace;
				recycler = h;
				if(HumanRecyRace == 'i') {
					HumanSide = SIDE_ISDF;
					mySide = SIDE_SCION;
				}
				else if(HumanRecyRace == 'f') {
					HumanSide = SIDE_SCION;
					mySide = SIDE_ISDF;
				}

				//###Patch1.3
				if (GetDistance(enemy_recycler, recycler)>3200) iSBinterval=iSBinterval+15;
				else if (GetDistance(enemy_recycler, recycler)>2200) iSBinterval=iSBinterval+10;
				else if (GetDistance(enemy_recycler, recycler)>1200) iSBinterval=iSBinterval+5;
			}

			// Always get CPU race the first timestep also.
			int ShellRace=GetVarItemInt("network.session.ivar13");
			CPUTeamRace=ShellRace;
			if(CPUTeamRace == 'f')
				mySide = SIDE_SCION; // Computer team is Scion
			else
				mySide = SIDE_ISDF; // Computer team is ISDF
		#ifdef _DEBUG
			OpenLogfile();
			fprintf(logfpout,"ShellRace overrode mySide to %d\n",mySide);
			fprintf(logfpout,"StratTeamRace='%c' . CPUTeamRace='%c'\n",StratTeamRace,CPUTeamRace);
		#endif
		}
	}

	bool IsTurret=false;
	if(strnicmp(ODFName+1,"vturr",5) == 0)
		IsTurret = true;
	
	// Set skill levels for humans
	if (GetTeamNum(h)!=comp_team) {

		int UseTurretSkill=TurretAISkill;
		int UseNonTurretSkill=NonTurretAISkill;
#if 0
		if(IsStartingVehicles) {
			if(UseTurretSkill > 0)
				UseTurretSkill--;  // bottoms out at zero.
			if(UseNonTurretSkill > 0)
				UseNonTurretSkill--;  // bottoms out at zero.
		}
#endif

		if(IsTurret)
			SetSkill(h,UseTurretSkill);
		else
			SetSkill(h,UseNonTurretSkill);
	}


	//Process computer team units
	if (GetTeamNum(h)==comp_team) {

		int UseTurretSkill=CPUTurretAISkill;
		int UseNonTurretSkill=CPUNonTurretAISkill;
		if(IsStartingVehicles) {
			if(UseTurretSkill > 0)
				UseTurretSkill--;  // bottoms out at zero.
			if(UseNonTurretSkill > 0)
				UseNonTurretSkill--;  // bottoms out at zero.
		}

		if(IsTurret)
			SetSkill(h,UseTurretSkill);
		else
			SetSkill(h,UseNonTurretSkill);

		if(bIraqiMode) {
			// Nerf CPU team for quick testing.
			SetCurHealth(h,1);
			SetCurAmmo(h,1);
			SetMaxHealth(h,1);
			SetMaxAmmo(h,1);
			SetSkill(h,0);
		}

		//###Version2.0
		if ((strnicmp(ODFName+1,"vscav",5) == 0)
			|| (strnicmp(ODFName+1,"vserv",5) == 0))
		{
			SetSkill(h,G66CPUNonCmbtSkill);
		}

		//###Patch1.4
		// Scav cleanup code suggested by Nathan Mates 7/20/01:
		if (strnicmp(ODFName+1,"vscav",5) == 0) 
		{
			// Add new scav to list:
			if(NumCPUScavs<MaxCPUScavs) CPUScavList[NumCPUScavs++] = h;

			// Cleanup if number of scavs reaches maximum allowed: 
			if(NumCPUScavs>=MaxCPUScavs) {
				int i,j;

				DoTaunt(TAUNTS_Random);

				for(i=0,j=0;i<MaxCPUScavs;i++) {
					// Because we don't track the cases where scavs could
					// disappear from our list (destroyed, sniped, deployed), we
					// need to verify that it's still a vehicle scav on the same
					// team as it started on before we even consider destroying
					// it. If it doesn't meet those conditions, we no longer
					// need to keep track of it, as it's not a concern anymore.
					//
					// The oldest MinCPUScavs get to live. (CPUScavList[0] is
					// the oldest scav). Theoretically, the oldest scavs are the
					// furthest from the recycler, so killing them shouldn't
					// affect the gameplay too much. You could probably improve
					// this algorithm by keeping, say 10-15 scavs, that are more
					// than 150 meters from the recycler. That is left as an
					// exercise for the reader. :)

					if (IsAround(CPUScavList[i]) &&
						(GetTeamNum(CPUScavList[i])==comp_team) &&
						(IsOdfTypeFormat(CPUScavList[i],"vscav",GET_CFG)))
					{
						// Oldest Scavs get to live. Hopefully, they're the
						// furthest from the recycler.
						if((j<MinCPUScavs) || (h == CPUScavList[i]))
							CPUScavList[j++]=CPUScavList[i];
						else {
							SetNoScrapFlagByHandle(CPUScavList[i]);
							RemoveObject(CPUScavList[i]);
						}
					}
				} // Loop over all CPU scavs.

				// Note how many scavs there are now. This may be smaller than
				// MinCPUScavs if it's decided they don't need to be tracked
				// anymore (see criteria above)
				NumCPUScavs=j;

				// Clean up rest of list. [A bunch of 0s compress better when
				// transmitting across the network. Not that this is going to
				// kill the netcode to not do this, but I like doing this
				// anyhow.]
				for(i=NumCPUScavs;i<MaxCPUScavs;i++)
					CPUScavList[i]=0;
		
			} // Cleanup time triggered.
		} // ivscav or fvscav has was just created
		// end scav cleanup code. 


		//SetSkill(h,difficulty+1);
		//SetSkill(h,3);

		//SetSkill(h,G66CPUCombatSkill);
		//###Patch1.3
		if ((strnicmp(ODFName,"ibrtow",6) == 0)
			|| (strnicmp(ODFName,"fbrspir",7) == 0)
			|| (strnicmp(ODFName,"fvrpod",6) == 0)
			|| (strnicmp(ODFName,"fvmpod",6) == 0))
		{
			SetSkill(h,3);
		}
		else if ((strnicmp(ODFName,"ivrckt",6) == 0)
			|| (strnicmp(ODFName,"fvarch",6) == 0))
		{
			if ((iGameState == GS_LATE_GAME) 
				|| (iGameState == GS_COUP_DEGRAS) 
				|| (iGameState == GS_SIEGE) 
				|| (iGameState == GS_END_GAME)) {
				SetSkill(h,3);
			}
			else {
				SetSkill(h,G66CPUCombatSkill);
			}
		}

		/*
		if (//(!IsAlive(h)) && 
			((IsOdf(h,"fvtank66")) || (IsOdf(h,"fvarch"))))
		{
			for (int temp=0;temp<MAX_GOODIES;temp++)
			{
				if (goodies[temp]==NULL)
				{
					goodies[temp]=h;
					break;
				}
			}
		}
		*/
		
		if ((strnicmp(ODFName,"ibsbay",6) == 0)
			|| (strnicmp(ODFName,"fbdowe",6) == 0))
		{
			have_service = true;
		}

		else if ((strnicmp(ODFName,"ibtcen",6) == 0)
			|| (strnicmp(ODFName,"fbover",6) == 0))
		{
			hTechCtr = h;
			have_tech = true;
		}

		else if ((strnicmp(ODFName,"ibarmo",6) == 0)
			|| (strnicmp(ODFName,"fbstro",6) == 0))
		{
			have_armory = true;
		}

		else if (strnicmp(ODFName,"ibtrain",7) == 0)
		{
			have_train = true;
		}

		else if (strnicmp(ODFName,"ibbomb",6) == 0)
		{
			have_bbay = true;
		}

		else if (strnicmp(ODFName,"fbantm",6) == 0)
		{
			hTechCtr = h;
			have_antenna = true;
		}

		/////////////////////
		// SHIELD UPGRADES
		/////////////////////
		if (mySide==SIDE_SCION) {
			if ((strnicmp(ODFName,"fvscout",7) == 0) 
				|| (strnicmp(ODFName,"fvsent",6) == 0) 
				|| (strnicmp(ODFName,"fvarch",6) == 0) 
				|| (strnicmp(ODFName,"fvltank",7) == 0) 
				|| (strnicmp(ODFName,"fvtank",6) == 0) 
				|| (strnicmp(ODFName,"fvgorg",6) == 0))
			{
				if(HumanSide==SIDE_SCION) { // Human team is Scion
					if (have_armory) GiveWeapon(h,"gabsorb");
					//else if (have_antenna) GiveWeapon(h,"gdeflect");
					else if (have_service) GiveWeapon(h,"gshield");
				}
				else { //Human team is ISDF
					if (have_antenna && (iGameState == GS_EARLY_GAME)) 
						GiveWeapon(h,"gdeflect");
					else if (have_armory) GiveWeapon(h,"gabsorb");
					else if (have_service) GiveWeapon(h,"gshield");
				}
			}
			else if (strnicmp(ODFName,"fvfscout",8) == 0) {
				if(HumanSide==SIDE_SCION) { // Human team is Scion
					GiveWeapon(h,"gabsorb");
				}
				else { //Human team is ISDF
					if (GetNextRdmNum(0)%3==0) GiveWeapon(h,"gabsorb");
					else GiveWeapon(h,"gdeflect");
				}
			}
		}

		///////////////////////////
		// SCION WEAPON UPGRADES
		///////////////////////////
		if (mySide==SIDE_SCION) {
			if (strnicmp(ODFName,"fvscout",7) == 0) {
				if ((iUpgradeModulus>UPGRADE_NEVER)
					&& ((GetNextRdmNum(0)%iUpgradeModulus)>0)) {
					if (have_service && have_tech && (G66CPUAdvWeapons==CFG_ON)) GiveWeapon(h,"gactnc_c");
					else if (have_tech) GiveWeapon(h,"garc_c");
				}
				if (have_tech && (G66DifficultyLvl>CFG_HIGH) && (G66CPUAdvWeapons==CFG_ON)) 
					GiveWeapon(h,"gfountain");
				else if (have_service) GiveWeapon(h,"gseeker");
			}
			else if (strnicmp(ODFName,"fvturr",6) == 0)	{
				if (have_armory && have_service) GiveWeapon(h,"ggaussg66a");
				else if (have_armory) GiveWeapon(h,"gguardgn_a");
				else GiveWeapon(h,"giongn66a");
			}
			else if (strnicmp(ODFName,"fvsent",6) == 0) {
				if (have_service) GiveWeapon(h,"ggaussg66c");
				else GiveWeapon(h,"giongn66c");
			}
			else if (strnicmp(ODFName,"fvltank",7) == 0) {
				if (have_service && (GetNextRdmNum(0)%2==0)) 
					GiveWeapon(h,"ggaussg66c");
				else if (!have_armory) GiveWeapon(h,"gzapgn66c");
				else GiveWeapon(h,"giongn66c");
			}
			else if (strnicmp(ODFName,"fvtank",6) == 0) {
				if ((iUpgradeModulus>UPGRADE_NEVER)
					&& ((GetNextRdmNum(0)%iUpgradeModulus)>1)) {
					if (G66DifficultyLvl>CFG_NORMAL) {
						if (have_service && have_tech && (G66CPUAdvWeapons==CFG_ON)) GiveWeapon(h,"gshower_c");
						if (have_armory && have_tech && (G66CPUAdvWeapons==CFG_ON)) GiveWeapon(h,"gqteps66c");
					}
					else if (G66DifficultyLvl>CFG_LOW) {
						if (have_armory && have_tech && (G66CPUAdvWeapons==CFG_ON)) GiveWeapon(h,"gxenonstr");
						if (have_service) GiveWeapon(h,"ggaussg66c");
					}
					else if (have_tech) {
						GiveWeapon(h,"garc_c");
						GiveWeapon(h,"giongn66c");
					}
					else GiveWeapon(h,"giongn66c");
				}
			} 
			else if (strnicmp(ODFName,"fvartl",6) == 0) {
				if ((iUpgradeModulus>UPGRADE_NEVER)
					&& ((GetNextRdmNum(0)%iUpgradeModulus)>1)) {
					if (iGameState == GS_ASSAULT) {
						GiveWeapon(h,"ggasmrta");
					}
					else if ((iGameState == GS_LATE_GAME)
						|| (iGameState == GS_COUP_DEGRAS)) {
						if (G66DifficultyLvl>CFG_NORMAL && (G66CPUAdvWeapons==CFG_ON)) GiveWeapon(h,"ghypoxis");
						else if (G66CPUAdvWeapons==CFG_ON) GiveWeapon(h,"gjaxmtr66");
					}
				}
			}
			else if (strnicmp(ODFName,"fvwalk",6) == 0)	{
				if (strnicmp(ODFName,"fvwalk66s",9) == 0) 
					if (!have_armory) GiveWeapon(h,"gzapgn66a");
				else if ((iUpgradeModulus>UPGRADE_NEVER) 
					&& ((GetNextRdmNum(0)%iUpgradeModulus)>1)) {
					if (have_service && have_tech && (G66CPUAdvWeapons==CFG_ON)) GiveWeapon(h,"gshower_a");
					else if (have_service && have_armory) GiveWeapon(h,"gvenom_a");
				}
			}
			else if (strnicmp(ODFName,"fvatank",7) == 0) {
				if ((iUpgradeModulus>UPGRADE_NEVER) && ((GetNextRdmNum(0)%iUpgradeModulus)>2)) {
					if (have_tech && (G66DifficultyLvl>CFG_HIGH) && (G66CPUAdvWeapons==CFG_ON)) { 
						GiveWeapon(h,"gtechnox_c");	//Cannon
						GiveWeapon(h,"gqteps66c");	//Gun
					}
					else {
						if (have_armory && (G66CPUAdvWeapons==CFG_ON)) GiveWeapon(h,"gomburst2_c");	//Cannon
						if (have_service) GiveWeapon(h,"ggaussg66c");	//Gun
					}
				}
				else if ((iGameState == GS_SIEGE) 
					|| (iGameState == GS_END_GAME)) {
					if (have_tech) {
						GiveWeapon(h,"gsonic_c");	//Cannon
						GiveWeapon(h,"giongn66c");	//Gun
					}
					else GiveWeapon(h,"giongn66c");
				}
				else GiveWeapon(h,"giongn66c");
			}
			else if (strnicmp(ODFName,"fvgorg",6) == 0) {
				if (G66DifficultyLvl>CFG_NORMAL) {
					if (((GetNextRdmNum(0)%2) == 0) && (G66CPUAdvWeapons==CFG_ON)) GiveWeapon(h,"gomburst2_c");
				}
				else {
					if ((GetNextRdmNum(0)%2) == 0) GiveWeapon(h,"gmedusa66a");
				}
			}
		}

		//////////////////////////
		// ISDF WEAPON UPGRADES
		//////////////////////////
		else {
			if (strnicmp(ODFName,"ivscout",7) == 0) {
				if (have_service) GiveWeapon(h,"glaser66c");
				else if (have_armory) GiveWeapon(h,"gchaingn66c");
				else GiveWeapon(h,"gminign66c");

				if ((G66DifficultyLvl>CFG_LOW) 
					&& (have_armory) && (have_tech)) {
					GiveWeapon(h,"gffld66");
				}

				if (G66DifficultyLvl>CFG_HIGH && (G66CPUAdvWeapons==CFG_ON)) GiveWeapon(h,"gfountain");
				else GiveWeapon(h,"gproxmin");
			}
			else if (strnicmp(ODFName,"ivturr",6) == 0) {
				if (have_tech && (G66CPUAdvWeapons==CFG_ON)) GiveWeapon(h,"gfluxgn66a");
				else if (have_service) GiveWeapon(h,"glaser66a");
				else if (have_armory) GiveWeapon(h,"gchaingn66a");
				else GiveWeapon(h,"gminign66a");
			}
			else if (strnicmp(ODFName,"ivmbike",7) == 0) {
				if ((G66DifficultyLvl>CFG_NORMAL) 
					&& (have_armory) && (have_tech)) {
					GiveWeapon(h,"gffld66");
				}
				else if ((G66DifficultyLvl>CFG_LOW) && (have_armory)) GiveWeapon(h,"gproxmin");
			}
			else if (strnicmp(ODFName,"ivmisl",6) == 0) {
				if (have_armory && have_train && (G66CPUAdvWeapons==CFG_ON)) GiveWeapon(h,"gheatrkt_c");
				else if (have_armory) GiveWeapon(h,"gshadow_c");

				if ((G66DifficultyLvl>CFG_LOW) 
					&& (have_armory)
					&& (have_tech)) {
					GiveWeapon(h,"gffld66");
				}
			}
			else if (strnicmp(ODFName,"ivltank",7) == 0) {
				if (have_armory) GiveWeapon(h,"gshadow_c");
				if (iGameState != GS_EARLY_GAME) GiveWeapon(h,"gatstab_c");
			}
			else if (strnicmp(ODFName,"ivtank",6) == 0) {
				if (have_armory) GiveWeapon(h,"gchaingn66c");
				else GiveWeapon(h,"gminign66c");

				if (have_armory) {
					if (have_tech) GiveWeapon(h,"gplasma_c");
					else if (have_service) GiveWeapon(h,"gspstab_c");
				}

				if ((G66DifficultyLvl>CFG_LOW) 
					&& (have_armory)
					&& (have_tech)) {
					GiveWeapon(h,"gffld66");
				}
			}
			else if (strnicmp(ODFName,"ivrckt",6) == 0)
			{
				if ((iGameState == GS_LATE_GAME) 
					|| (iGameState == GS_COUP_DEGRAS) 
					|| (iGameState == GS_SIEGE) 
					|| (iGameState == GS_END_GAME)) {
					GiveWeapon(h,"gfafmsl_c");
				}
				else {
					if ((iUpgradeModulus>UPGRADE_NEVER)
						&& ((GetNextRdmNum(0)%iUpgradeModulus)>1)) {
						if (have_armory && have_train && (G66CPUAdvWeapons==CFG_ON)) GiveWeapon(h,"gheatrkt_c");
					}
				}
			}
			else if (strnicmp(ODFName,"ivintc",6) == 0)	{
				GiveWeapon(h,"grktbomb_c");
			}
			else if (strnicmp(ODFName,"ivatank",7) == 0) {
				//GiveWeapon(h,"gmortar");
				if ((iUpgradeModulus>UPGRADE_NEVER) 
					&& ((GetNextRdmNum(0)%iUpgradeModulus)>1)) {
					if (have_armory && have_service && have_tech && (G66CPUAdvWeapons==CFG_ON)) 
						GiveWeapon(h,"ghelion_a");
				}
			}
			else if (strnicmp(ODFName,"ivltwalk",8) == 0) {
				if ((iUpgradeModulus>UPGRADE_NEVER)
					&& ((GetNextRdmNum(0)%iUpgradeModulus)>1)) {
					if (have_tech && (G66CPUAdvWeapons==CFG_ON)) GiveWeapon(h,"ghellbr66a");
					else if (have_service) GiveWeapon(h,"glaser66a");
				}
			}
			else if (strnicmp(ODFName,"ivwalk",6) == 0) {
				if (G66DifficultyLvl>CFG_HIGH && (G66CPUAdvWeapons==CFG_ON)) {
					GiveWeapon(h,"gtechnox_c");
				}
				else if ((iUpgradeModulus>UPGRADE_NEVER) 
					&& ((GetNextRdmNum(0)%iUpgradeModulus)>1)) {
					if (have_armory && have_service && have_tech && (G66CPUAdvWeapons==CFG_ON)) 
						GiveWeapon(h,"ghelion_c");
				}
				else if ((iGameState == GS_SIEGE) 
					|| (iGameState == GS_END_GAME)) {
					GiveWeapon(h,"gplasma_c");
				}
			}

			//###Version2.0
			//give siege tank the siege cannon
			else if (strnicmp(ODFName,"ivstank66x",10) == 0) {
				if ((G66DifficultyLvl>CFG_NORMAL) && (G66RogueAttack==CFG_ON)) {
					GiveWeapon(h,"gsgcann");
				}
			}
		}
		/////////////////////////
		// END WEAPON UPGRADES
		/////////////////////////


		//Defend constructors
		if (strnicmp(ODFName+1,"vcons",5) == 0)	{
			char BuildODF[16];
			memset(BuildODF,0,sizeof(BuildODF)); 

			if (mySide==SIDE_SCION) {
				if (have_service) strcpy(BuildODF,"fvltank66m");
				else  strcpy(BuildODF,"fvsent66");
			}
			else {
				if (have_service) strcpy(BuildODF,"ivltank66m");
				else  strcpy(BuildODF,"ivscout66");
			}
			if (hDefender=BuildObject(BuildODF,comp_team,"build1")) {
				Defend2(hDefender,h);
			}
			if (iGameState != GS_EARLY_GAME) {
				if (hDefender=BuildObject(BuildODF,comp_team,"build2")) {
					Defend2(hDefender,h);
				}
			}
		}


		//Deploy a Turret with each Extractor
		if (strnicmp(ODFName+1,"bscav",5) == 0)	{
			extractor_count++;
			if (extractor_count>2) {
				char TurretODF[16];
				memset(TurretODF,0,sizeof(TurretODF)); 
				if (mySide==SIDE_SCION) strcpy(TurretODF,"fvturr66");
				else strcpy(TurretODF,"ivturr66");
				if (hDefender=BuildObject(TurretODF,comp_team,"build1")) {
					//Defend2(hDefender,h);
					GetPosition(h,vPosition);
					vPosition=GetPositionNear(vPosition,20.0f,25.0f);
					hX=BuildObject("npscrx",0,vPosition);
					Goto(hDefender,hX);
				}
			}
			if (extractor_count>3) {
				char BuildODF[16];
				memset(BuildODF,0,sizeof(BuildODF)); 

				int iLimit = (GetNextRdmNum(0)%2) + 1;
				for (iX=0; iX<(iLimit); iX++) {
					if (mySide==SIDE_SCION) {
						if (have_service) strcpy(BuildODF,"fvltank66m");
						else  strcpy(BuildODF,"fvsent66");
					}
					else {
						if (have_service) strcpy(BuildODF,"ivltank66m");
						else  strcpy(BuildODF,"ivscout66");
					}
					if (hDefender=BuildObject(BuildODF,comp_team,"build1")) Defend2(hDefender,h);
				}
			}
		}

		//Track Subversion Unit
		if (bSubvertGrp) {
			if ((strnicmp(ODFName,"xvsat66x",8) == 0)
				|| (strnicmp(ODFName,"fvgorg66x",9) == 0)
				|| (strnicmp(ODFName,"fvatank66x",10) == 0))
			{
				hSubverter = h;
				GiveWeapon(h,"gsubvert3_c");
			#if defined	LOGFILE
				TIMEPRINT;
				TRACE(" - Subversion Unit Added \n");
				LogOdfName(h);
			#endif
			}
		}

		//Track Patrol Units
		if (IsPatrolUnit(h)) {
			for (iX=0; iX<MAX_PATROL_UNITS; ++iX) {
				iPatrolptrX = *(iPatrolptr + iX);
				if (*iPatrolptrX==NULL) {
					*iPatrolptrX++=h;
					*iPatrolptrX=0;
					//AddToMessagesBox("Tracking Patrol Unit");
				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Tracking Patrol Unit \n");
					LogOdfName(h);
				#endif
					break;
				}
			}
			if (iX>=MAX_PATROL_UNITS) {
				AddSurplusUnit(h);
			}
		}

		//Track Leader Units
		else if (IsLeaderUnit(h)) {
			for (iX=0; iX<MAX_LEAD_UNITS; ++iX) {
				iLeadptrX = *(iLeadptr + iX);
				if (*iLeadptrX==NULL) {
					*iLeadptrX++=h;
					*iLeadptrX=0;
					//AddToMessagesBox("Tracking Leader Unit");
				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Tracking Leader Unit \n");
					LogOdfName(h);
				#endif
					break;
				}
			}
			if (iX>=MAX_LEAD_UNITS) {
				AddSurplusUnit(h);
			}
		}

		//###Version2.0
		//Track Service Units
		else if (strnicmp(ODFName+1,"vserv",5) == 0)
		{
			for (iX=0; iX<MAX_SERVICE_UNITS; ++iX) {
				iServiceptrX = *(iServiceptr + iX);
				if (*iServiceptrX==NULL) {
					*iServiceptrX++=h;
					*iServiceptrX=0;
					//AddToMessagesBox("Tracking Service Unit");
				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Tracking Service Unit \n");
					LogOdfName(h);
				#endif
					break;
				}
			}
			if (iX>=MAX_SERVICE_UNITS) {
				AddSurplusUnit(h);
			}
		}

		//###Version2.0
		//Track Support Units
		else if (IsSupportUnit(h)) {
			for (iX=0; iX<MAX_SUPPORT_UNITS; ++iX) {
				iSupportptrX = *(iSupportptr + iX);
				if (*iSupportptrX==NULL) {
					*iSupportptrX++=h;
					*iSupportptrX=0;
				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Tracking Support Unit \n");
					LogOdfName(h);
				#endif
					break;
				}
			}
			if (iX>=MAX_SUPPORT_UNITS) {
				AddSurplusUnit(h);
			}
		}

		//bomber initial attack
		else if (strnicmp(ODFName,"ivbomb",6) == 0)
		{
			if ((iGameState == GS_SIEGE) || (iGameState == GS_END_GAME) || (iGameState == GS_ASSAULT)) {
				hTarget = SelectTarget(GET_BASE);
			}
			else {
				hTarget = SelectTarget(GET_ANY);
			}
			Attack(h,hTarget);
			//AddToMessagesBox("Bomber Initial Attack");
		#if defined	LOGFILE
			TIMEPRINT;
			TRACE(" - Bomber Initial Attack \n");
		#endif
			hBomber = h;
			iBomberAttackInterval = time_count + ((GetNextRdmNum(1)%7 + iBaseBomberInterval)*600 + (GetNextRdmNum(2)%30)*10);
		}
	}


	//Process human team units
	//if ((myGoal==0) && (GetTeamNum(h)==strat_team)) {
	if ((GetTeamNum(h)==strat_team) && (!bHTRecyPlaced)) {
		if (strnicmp(ODFName+1,"brecy",5) == 0) {
			if(!bPastAIP0) {		//### BZ2 1.3 BETA
				bPastAIP0 = true;	//### BZ2 1.3 BETA
				SelectEarlyAIP(G66EarlyAIP);	//###Version2.0
				bHTRecyPlaced=true;
			#if defined	LOGFILE
				TIMEPRINT;
				TRACE(" - Human Recycler Placed \n");
			#endif
			}
		} 
	}

	if (GetTeamNum(h)==strat_team) {
		//###Version2.0
		//set HT armory switch
		if ((strnicmp(ODFName,"ibarmo",6) == 0)
			|| (strnicmp(ODFName,"fbstro",6) == 0))
		{
			HT_have_armory = true;
		}

		//###Version2.0
		if ((!HT_have_armory) || (!start_done)) {
			// no armory
			if ((strnicmp(ODFName,"ivtank",6) == 0)
			|| (strnicmp(ODFName,"ivscout",7) == 0)) {
				GiveWeapon(h,"gminign66c");
			}
			else if (strnicmp(ODFName,"ivturr",6) == 0) {
				GiveWeapon(h,"gminign66a");
			}
			else if ((strnicmp(ODFName,"fvtank",6) == 0)
			|| (strnicmp(ODFName,"fvsent",6) == 0) 
			|| (strnicmp(ODFName,"fvltank",7) == 0)
			|| (strnicmp(ODFName,"fvatank",7) == 0)) {
				GiveWeapon(h,"giongn66c");
			}
			else if (strnicmp(ODFName,"fvturr",6) == 0) {
				GiveWeapon(h,"giongn66a");
			}
		}
		
		//set initial skill level
		if (IsSkillUnit(h)) {
			for (iX=0; iX<MAX_HUMAN_UNITS; ++iX) {
				iHumanptrX = *(iHumanptr + iX);
				if (*iHumanptrX==NULL) {
					*iHumanptrX++=h;  //unit id
					*iHumanptrX++=0;  //number kills
					*iHumanptrX=1;    //skill level

					//###Patch1.3
					//moved to here to provide for subversion
					if (bSkillProgression) {
						if (G66DifficultyLvl==CFG_LOW) {
							SetSkill(h,2);
						}
						else {
							SetSkill(h,1);
						}
					}
					else {
						SetSkill(h,G66HTCombatSkill);
					}

					break;
				}
			}
			if (iX>=MAX_HUMAN_UNITS) {
				SetSkill(h,G66HTCombatSkill);
			}
		}
		else if ((strnicmp(ODFName+1,"vscav",5) == 0)
			|| (strnicmp(ODFName+1,"vserv",5) == 0))
		{
			SetSkill(h,G66HTNonCmbtSkill);
		}
		else if ((strnicmp(ODFName,"ibrtow",6) == 0)
			|| (strnicmp(ODFName,"fbrspir",7) == 0)
			|| (strnicmp(ODFName,"fvrpod",6) == 0)
			|| (strnicmp(ODFName,"fvmpod",6) == 0)
			|| (strnicmp(ODFName,"fvartl",6) == 0))
		{
			SetSkill(h,3);
		}
		else {
			if (G66DifficultyLvl==CFG_LOW) {
				SetSkill(h,3);
			}
			else {
				SetSkill(h,2);
			}
		}
		
		//set unit to human team
		SetTeamNum(h,1);

		//###Version2.0
		//track gun towers
		if ((strnicmp(ODFName,"ibgtow",6) == 0)
			|| (strnicmp(ODFName,"ibrtow",6) == 0)
			|| (strnicmp(ODFName,"fbspir",6) == 0)
			|| (strnicmp(ODFName,"fbRspir",7) == 0))
		{
			
			for (iX=0; iX<MAX_HT_GUNTWRS; ++iX) {
				if (*(iHTGTptr+iX)==NULL) {
					*(iHTGTptr+iX)=h;
					break;
				}
			}
		#if defined	LOGFILE
			TIMEPRINT;
			TRACE(" - Tracking Human Gun Tower \n");
			LogOdfName(h);
		#endif
		}

		//###Version2.0
		//track extractors
		else if ((strnicmp(ODFName+1,"bscav",5) == 0)
			|| (strnicmp(ODFName+1,"bscup",5) == 0))
		{
			for (iX=0; iX<MAX_HT_EXTRS; ++iX) {
				if (*(iHTExtrptr+iX)==NULL) {
					*(iHTExtrptr+iX)=h;
					break;
				}
			}
		#if defined	LOGFILE
			TIMEPRINT;
			TRACE(" - Tracking Human Extractor \n");
			LogOdfName(h);
		#endif
		}

		// switch to late game if human team builds bomber bay
		else if (strnicmp(ODFName,"ibbomb",6) == 0)
		{
			if ((iGameState == GS_EARLY_GAME) 
				|| (iGameState == GS_MIDDLE_GAME)) {
				//////////////////////////////
				//SWITCH TO LATE-GAME AIP FILE
				//////////////////////////////
				
				//AddToMessagesBox("Switching to Late-Game AIP");
				DispatchLeaderUnits(GET_BASE);	//###Version2.0
				DispatchSupportUnits(GET_BASE);	//###Version2.0
				DispatchSurplus(GET_BASE);		//###Version2.0

				if (!IsAround(recycler)) {
				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Human Team Bomber built, switching to Cous de Gras AIP\n");
				#endif
					iGameState = GS_COUP_DEGRAS;
					SetCPUAIPlan(mySide,HumanSide,AIPTypeC);
				}
				else {
				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Human Team Bomber built, switching to late-game AIP\n");
				#endif
					iGameState = GS_LATE_GAME;
					SetCPUAIPlan(mySide,HumanSide,AIPTypeL);
				}
			}
		}
		
		//count assault vehicles for anti-assault threshold
		else if ((strnicmp(ODFName+1,"vatank",6) == 0)
			|| (strnicmp(ODFName,"ivwalk",6) == 0)
			|| (strnicmp(ODFName,"fvgorg",6) == 0))
		{
			assault_counter++;
		#if defined	LOGFILE
			TIMEPRINT;
			TRACE1(" - Assault Counter Increased: %d\n", assault_counter);
			LogOdfName(h);
		#endif
		}

		//count secondary assault vehicles for anti-assault threshold
		else if ((strnicmp(ODFName,"fvwalk",6) == 0)
			|| (strnicmp(ODFName,"ivrckt",6) == 0))
		{
			assault_counter2++;
		#if defined	LOGFILE
			TIMEPRINT;
			TRACE1(" - Secondary Assault Counter Increased: %d\n", assault_counter2);
			LogOdfName(h);
		#endif
		}
	}

	//### BZ2 1.3 BETA:
	if((!bPastAIP0) && (FirstAIPSwitchTime > 0) && (turn_counter > FirstAIPSwitchTime)) {
		bPastAIP0 = true;
		SelectEarlyAIP(G66EarlyAIP);	//###Version2.0
	}
}


void instantMission::DeleteObject(Handle h) {

	bool bFoundIt;
	Handle hNearestEnemy;
	Handle hShooter;
	Handle hTarget;
	int iShooterKills;
	int iShooterSkill;
	int iX;

	int *iLeadptrX;
	int *iLeadptrZ;
	int *iServiceptrX;
	int *iServiceptrY;
	int *iServiceptrZ;
	int *iSupportptrX;
	int *iSupportptrY;
	int *iSupportptrZ;
	int *iPatrolptrX;
	int *iPatrolptrZ;
	int *iHTExtrptrZ;
	int *iHTGTptrZ;
	int *iSurplusptrZ;
	int *iHumanptrX;
	int *iHumanptrZ;

	// Always grab the ODF name out, if possible. Makes life much easier in here.
	char ODFName[32];
	memset(ODFName,0,sizeof(ODFName)); // Do this *before*every* call like this
	if(IsOdf(h,ODFName)) 
	{
		// Local varb is now setup... 
	}
	else 
	{
		// Failed to get anything. Uhoh. Clear this so our strcmps will be
		// guaranteed to fail.
		memset(ODFName,0,sizeof(ODFName));
	}

	//Human Team
	if (GetTeamNum(h)==strat_team) 
	{
		//decrease assault counter
		if ((strnicmp(ODFName+1,"vatank",6) == 0)
			|| (strnicmp(ODFName,"ivwalk",6) == 0)
			|| (strnicmp(ODFName,"fvgorg",6) == 0)) 
		{
			--assault_counter;
		#if defined	LOGFILE
			TIMEPRINT;
			TRACE1(" - Assault Counter Decreased: %d\n", assault_counter);
			LogOdfName(h);
		#endif
		}
		//decrease secondary assault counter
		else if ((strnicmp(ODFName,"fvwalk",6) == 0)
			|| (strnicmp(ODFName,"ivrckt",6) == 0)) 
		{
			--assault_counter2;
		#if defined	LOGFILE
			TIMEPRINT;
			TRACE1(" - Secondary Assault Counter Decreased: %d\n", assault_counter2);
			LogOdfName(h);
		#endif
		}

		//###Version2.0
		//reset HT armory switch if armory is destroyed
		if ((strnicmp(ODFName,"ibarmo",6) == 0)
			|| (strnicmp(ODFName,"fbstro",6) == 0))
		{
			HT_have_armory = false;
		}

		//delete units from skill progression array
		//move last unit in array to open slot
		if (IsSkillUnit(h)) 
		{
			bFoundIt=false;
			for (iX=0; iX<MAX_HUMAN_UNITS; ++iX) 
			{
				iHumanptrX = *(iHumanptr+iX);
				//look for the deleted unit
				if (*iHumanptrX==h) 
				{
					//clear the deleted unit's slot
					iHumanptrZ=iHumanptrX;
					*iHumanptrX++=NULL;  //unit id
					*iHumanptrX++=NULL;  //number kills
					*iHumanptrX=NULL;    //skill level
					bFoundIt=true;
				}
				//look for the last unit
				else if (*iHumanptrX==NULL) 
				{
					if (bFoundIt) 
					{
						//move the last unit to the open slot
						iHumanptrX = *(iHumanptr+(iX-1));
						*iHumanptrZ++ = *iHumanptrX;
						*iHumanptrX++ = NULL;  //unit id
						*iHumanptrZ++ = *iHumanptrX;
						*iHumanptrX++ = NULL;  //number kills
						*iHumanptrZ = *iHumanptrX;
						*iHumanptrX = NULL;    //skill level
						break;
					}
				}
			}
		}

		//###Version2.0
		//delete units from gun tower array
		//move last unit in array to open slot
		if ((strnicmp(ODFName,"ibgtow",6) == 0)
			|| (strnicmp(ODFName,"ibrtow",6) == 0)
			|| (strnicmp(ODFName,"fbspir",6) == 0)
			|| (strnicmp(ODFName,"fbRspir",7) == 0))	
		{
			bFoundIt=false;
			for (iX=0; iX<MAX_HT_GUNTWRS; ++iX) 
			{
				//look for the deleted unit
				if (*(iHTGTptr+iX)==h) 
				{
					//clear the deleted unit's slot
					*(iHTGTptr+iX)=NULL;
					iHTGTptrZ=(iHTGTptr+iX);
					bFoundIt=true;
				}
				//look for the last unit
				else if (*(iHTGTptr+iX)==NULL) 
				{
					//move the last unit to the open slot
					if (bFoundIt) 
					{
						*iHTGTptrZ=*(iHTGTptr+(iX-1));
						*(iHTGTptr+(iX-1))=NULL;
						break;
					}
				}
			}
		}

		//###Version2.0
		//delete units from extractor array
		//move last unit in array to open slot
		else if ((strnicmp(ODFName+1,"bscav",5) == 0)
			|| (strnicmp(ODFName+1,"bscup",5) == 0)) 
		{
			bFoundIt=false;
			for (iX=0; iX<MAX_HT_EXTRS; ++iX) 
			{
				//look for the deleted unit
				if (*(iHTExtrptr+iX)==h) 
				{
					//clear the deleted unit's slot
					*(iHTExtrptr+iX)=NULL;
					iHTExtrptrZ=(iHTExtrptr+iX);
					bFoundIt=true;
				}
				//look for the last unit
				else if (*(iHTExtrptr+iX)==NULL) 
				{
					//move the last unit to the open slot
					if (bFoundIt) 
					{
						*iHTExtrptrZ=*(iHTExtrptr+(iX-1));
						*(iHTExtrptr+(iX-1))=NULL;
						break;
					}
				}
			}
		}
	}

	//Computer Team
	else if (GetTeamNum(h)==comp_team) 
	{
		//decrease extractor count
		if (strnicmp(ODFName+1,"bscav",5) == 0)	{
			--extractor_count;
		}

		//check for skill progression
		if (bSkillProgression) 
		{ 
			hShooter = GetWhoShotMe(h);
			if ((!IsPlayer(hShooter)) && (IsSkillUnit(hShooter))) 
			{
				for (iX=0; iX<MAX_HUMAN_UNITS; ++iX) 
				{
					iHumanptrX = *(iHumanptr + iX);
					if (*iHumanptrX==NULL) 
					{
						break;
					}						
					else if (*iHumanptrX==hShooter) 
					{
						iShooterKills=*(++iHumanptrX)+1;
						switch (G66DifficultyLvl) 
						{
						case CFG_LOW:
						if (iShooterKills>1) iShooterSkill=3;
						if (iShooterKills>0) iShooterSkill=2;
							break;
						case CFG_NORMAL:
							if (iShooterKills>2) iShooterSkill=3;
							if (iShooterKills>0) iShooterSkill=2;
							break;
						case CFG_HIGH:
							if (iShooterKills>4) iShooterSkill=3;
							if (iShooterKills>1) iShooterSkill=2;
							break;
						case CFG_INSANE:
							if (iShooterKills>5) iShooterSkill=3;
							if (iShooterKills>2) iShooterSkill=2;
							break;
						default:
							if (iShooterKills>2) iShooterSkill=3;
							if (iShooterKills>0) iShooterSkill=2;
							break;
						}
						*iHumanptrX++=iShooterKills;  //number kills
						if (*iHumanptrX<iShooterSkill) 
						{
							*iHumanptrX=iShooterSkill;    //skill level
							SetSkill(hShooter,iShooterSkill);
						}
						break;
					}
				}
			}
		}

		//reset armory switch if armory is destroyed
		if ((strnicmp(ODFName,"ibarmo",6) == 0)
			|| (strnicmp(ODFName,"fbstro",6) == 0))
		{
			have_armory = false;
		}

		else if ((strnicmp(ODFName,"ibsbay",6) == 0)
			|| (strnicmp(ODFName,"fbdowe",6) == 0))
		{
			have_service = false;
		}

		else if ((strnicmp(ODFName,"ibtcen",6) == 0)
			|| (strnicmp(ODFName,"fbover",6) == 0))
		{
			have_tech = false;
		}

		else if (strnicmp(ODFName,"ibtrain",7) == 0)
		{
			have_train = false;
		}

		else if (strnicmp(ODFName,"ibbomb",6) == 0)
		{
			have_bbay = false;
		}

		else if (strnicmp(ODFName,"fbantm",6) == 0)
		{
			have_antenna = false;
		}

		//remove deleted units from service array
		//move the last unit in the array to the opened slot
		else if (strnicmp(ODFName+1,"vserv",5) == 0)
		{
			bFoundIt=false;		
			for (iX=0; iX<MAX_SERVICE_UNITS; ++iX) 
			{
				iServiceptrX = *(iServiceptr+iX);
				//look for the deleted unit
				if (*iServiceptrX==h) 
				{
					//clear the deleted unit's slot
					iServiceptrZ=iServiceptrX;
					*iServiceptrX++=NULL;
					*iServiceptrX=NULL;
					bFoundIt=true;
				}
				//look for the last unit
				else if (*iServiceptrX==NULL) 
				{
					//move the last unit to the open slot
					if (bFoundIt) 
					{
						iServiceptrX = *(iServiceptr+(iX-1));
						*iServiceptrZ++ = *iServiceptrX;
						*iServiceptrX++ = NULL;
						*iServiceptrZ = *iServiceptrX;
						*iServiceptrX = NULL;
						break;
					}
				}
			}
		}

		//remove deleted units from patrol array
		//move the last unit in the array to the opened slot
		else if (IsPatrolUnit(h)) 
		{
			bFoundIt=false;
			for (iX=0; iX<MAX_PATROL_UNITS; ++iX) 
			{
				iPatrolptrX = *(iPatrolptr+iX);
				//look for the deleted unit
				if (*iPatrolptrX==h) 
				{
					//clear the deleted unit's slot
					iPatrolptrZ = iPatrolptrX;
					*iPatrolptrX++ = NULL;
					*iPatrolptrX = 0;
					bFoundIt=true;
				}
				//look for the last unit
				else if (*iPatrolptrX==NULL) 
				{
					//move the last unit to the open slot
					if (bFoundIt) 
					{
						iPatrolptrX = *(iPatrolptr+(iX-1));
						*iPatrolptrZ++ = *iPatrolptrX;
						*iPatrolptrX++ = NULL;
						*iPatrolptrZ = *iPatrolptrX;
						*iPatrolptrX = 0;
						break;
					}
				}
			}
		}

		//remove deleted units from leader array
		//move the last unit in the array to the opened slot
		else if (IsLeaderUnit(h)) 
		{
			bFoundIt=false;
			for (iX=0; iX<MAX_LEAD_UNITS; ++iX) 
			{
				iLeadptrX = *(iLeadptr + iX);
				//look for the last unit
				if (*iLeadptrX==NULL) 
				{
					//move the last unit to the open slot
					if (bFoundIt) 
					{
						iLeadptrX = *(iLeadptr+(iX-1));
						*iLeadptrZ++ = *iLeadptrX;
						*iLeadptrX++ = NULL;
						*iLeadptrZ = *iLeadptrX;
						*iLeadptrX = NULL;
						break;
					}
				}
				//look for the deleted unit
				else if (*iLeadptrX==h) 
				{
					//clear the deleted unit's slot
					iLeadptrZ=iLeadptrX;
					*iLeadptrX++=NULL;
					*iLeadptrX=NULL;
					bFoundIt=true;

					//reassign service units
					for (int iServ=0; iServ<MAX_SERVICE_UNITS; ++iServ) 
					{
						iServiceptrX = *(iServiceptr + iServ);
						iServiceptrY = iServiceptrX + 1;
						if (*iServiceptrX==NULL) 
						{
							break;
						}
						else if (*iServiceptrY==h) 
						{
							ServiceNearestLeader(iServiceptrX);
						}
					}
					
					//send followers to attack
					for (int iS=0; iS<MAX_SUPPORT_UNITS; ++iS) 
					{
						iSupportptrX = *(iSupportptr + iS);
						iSupportptrY = iSupportptrX + 1;
						if (*iSupportptrX==NULL) 
						{
							break;
						}
						else if (*iSupportptrY==h) 
						{
							*iSupportptrY=0;
							if (hNearestEnemy=GetNearestEnemy(*iSupportptrX)) 
							{
								Attack(*iSupportptrX, hNearestEnemy);
							}
							else {
							#if defined	LOGFILE
								TIMEPRINT;
								TRACE(" - Leader Destroyed, Support Unit Attacking \n");
								LogOdfName(h);
							#endif
								hTarget = SelectTarget(GET_ANY);
								Attack(*iSupportptrX,hTarget);
							}
						}
					}
				}
			}
		}

		//remove deleted units from surplus array
		//move the last unit in the array to the opened slot
		if (!bFoundIt) 
		{
			for (iX=0; iX<MAX_SURPLUS_UNITS; ++iX) 
			{
				//look for the deleted unit
				if (*(iSurplusptr+iX)==h) 
				{
					//clear the deleted unit's slot
					*(iSurplusptr+iX)=NULL;
					iSurplusptrZ=(iSurplusptr+iX);
					bFoundIt=true;
				}
				//look for the last unit
				else if (*(iSurplusptr+iX)==NULL) 
				{
					//move the last unit to the open slot
					if (bFoundIt) 
					{
						*iSurplusptrZ=*(iSurplusptr+(iX-1));
						*(iSurplusptr+(iX-1))=NULL;
						break;
					}
				}
			}
		}

		//remove deleted units from support array
		//move the last unit in the array to the opened slot
		if (!bFoundIt) 
		{
			if (IsSupportUnit(h)) 
			{
				for (iX=0; iX<MAX_SUPPORT_UNITS; ++iX) 
				{
					iSupportptrX = *(iSupportptr + iX);
					//look for the deleted unit
					if (*iSupportptrX==h)
					{
						//clear the deleted unit's slot
						iSupportptrZ = iSupportptrX;
						*iSupportptrX++ = NULL;
						*iSupportptrX = NULL;
						bFoundIt=true;
					}
					//look for the last unit
					else if (*iSupportptrX==NULL) 
					{
						//move the last unit to the open slot
						if (bFoundIt) 
						{
							iSupportptrX = *(iSupportptr+(iX-1));
							*iSupportptrZ++ = *iSupportptrX;
							*iSupportptrX++ = NULL;
							*iSupportptrZ = *iSupportptrX;
							*iSupportptrX = NULL;
							break;
						}
					}
				}
			}
		}

		//check for snipage and make a sniped unit neutral
		hShooter = GetWhoShotMe(h);
		if (IsPlayer(hShooter) && IsPerson(hShooter)
			 && (GetTeamNum(h)==comp_team) && (!IsPerson(h)))SetTeamNum(h, 0);
		else {
			if ((G66DifficultyLvl>CFG_HIGH) && (G66CPUAdvWeapons==CFG_ON)
				&& ((strnicmp(ODFName,"fvscout",7) == 0)
				|| (strnicmp(ODFName,"ivscout",7) == 0))) {
				//destroy possible scout with fountain
				Damage(h, GetMaxHealth(h));
			}
		}
	}
}


void instantMission::CreateObjectives()
{
}


void instantMission::TestObjectives()
{
	// game end conditions will be handled by the strat code
}


void instantMission::Execute(bool *TeamIsSetUp, Handle *RecyclerHandles)
{
	player=GetPlayerHandle();
	turn_counter++;

	//###Version2.0
	//remove units queued for deletion
	int iX;
	for (iX=0; iX<MAX_DELETE_UNITS; ++iX) {
		if (*(iDeleteptr+iX)==NULL) {
			break;
		}
		RemoveObject(*(iDeleteptr+iX));
		*(iDeleteptr+iX) = NULL;
	}


	//execute general strategy
	DoGenericStrategy(TeamIsSetUp, RecyclerHandles);
	

	//###Version2.0
	//additional control logic
	if (start_done) {
		//assemble assault units
		if ((time_count%ASSEMBLY_INT)==0) AssembleUnits();

		//dispatch assault squads
		if ((time_count%iLeaderInterval)==0) AssaultDispatch();

		//break assault squads at human base
		if ((time_count%ASSAULT_BREAK_INT)==0) AssaultBreak();

		//dispatch patrols
		if ((time_count%iPatrolInterval)==0) DispatchPatrols();

		//patrol switching
		if ((time_count%PATROL_SWITCH)==0) SwitchPatrols();

		//check for Scion subversion
		//if ((time_count%SUBVERT_CHECK)==0) {
		if (bSubvertGrp && (mySide==SIDE_SCION)) {
			if (IsAround(hSubverter)) CheckSubversion();
		}

		//dispatch surprise attacks
		if ((time_count%iSurpriseInterval)==0) {
			if ((G66DifficultyLvl>CFG_LOW) && (G66Surprises==CFG_ON)) DispatchSurprise(); 
		}

		//dispatch contradiction units
		if ((G66DifficultyLvl>CFG_LOW) 
			&& ((iGameState == GS_SIEGE) || (iGameState == GS_ASSAULT) || (iGameState == GS_END_GAME))) {
			if ((time_count%iContraInterval)==0) DispatchContradiction();
		}

		//dispatch surplus units
		if ((time_count%iSurplusInterval)==0) DispatchSurplus(GET_BASE);

		//dispatch idle service units
		if ((time_count%iServiceInterval)==0) DispatchService();

		//cleanup tracking arrays
		if ((time_count%ARRAY_CLEANUP)==0) ArrayCleanup();

		//earthquakes
		if (G66Quakes==CFG_ON) DoEarthquakes();

		//power-up crate drops
		if (time_count%(friend_reinforcement_time/2)==0) {
			if (G66HTCrateDrops==CFG_ON) CrateDrops();
		}

		//respawn CPU vehicles
		if ((G66DifficultyLvl>CFG_LOW) && (time_count%10==0)) RespawnCPUVehicles();
	}
}


int Rand(void)
{
	return (int)GetRandomFloat(32768);
}


void instantMission::DoGenericStrategy(bool *TeamIsSetUp, Handle *RecyclerHandles)
{
//#ifdef BLAHXBLAH
//	int a;

	Handle hX;
	Handle hTarget;
	Handle hAttacker;
	Handle hNearestEnemy;
	Handle hSiegeUnit;
	Handle hStarter;
	Handle hRcktPod;
	Handle hSupport;	//###Version2.0
	Handle hScrPool;	//###Version2.0

	char szTmpPath1[16] = {"\0"};	//###Version2.0
	char szTmpPath2[16] = {"\0"};	//###Version2.0
	char szTmpPath3[16] = {"\0"};	//###Version2.0
	char szBuildODF[16] = {"\0"};	//###Version2.0
	char szBuildPath[16] = {"\0"};	//###Version2.0

	int iStartGroup;
	int iX;
	int iCnt;			//###Version2.0
	int iRnd;			//###Version2.0
	int iPoolSelector;	//###Version2.0

	int *iLeadptrX;
	int *iLeadptrY;
	int *iServiceptrX;

	float fEQMagnitude=0.0f;

	Vector vPosition;	//###Patch1.3


 	time_count++;

	//Reset team colors:
	if (!bColorsDone) {
		ClearTeamColor(strat_team);
		if ((HumanSide==SIDE_SCION) && (mySide==SIDE_SCION)) { // Both Teams Scion
			SetTeamColor(comp_team, 31, 127, 95);  //green
		}
		else if ((HumanSide==SIDE_ISDF) && (mySide==SIDE_ISDF)) { // Both Teams ISDF
			SetTeamColor(comp_team, 31, 95, 127);  //blue
		}
		else {
			ClearTeamColor(comp_team);
		}
		bColorsDone=true;
	}

	//###Version2.0
	//get maximum patrol paths
	if (!bPatrolCntDone) {
		iMaxPatrol = 0;
		memset(szTmpPath1,0,sizeof(szTmpPath1));
		for (iCnt=1;iCnt<=MAX_PATROL_PATH;iCnt++) {
			sprintf(szTmpPath1, "patrol%d", iCnt);
			if (hX=BuildObject("npscrx",0,szTmpPath1)) {
				iMaxPatrol = iCnt;
				RemoveObject(hX);
			}
			else {
				break;
			}
		}
		TRACE1("  Patrol Paths: %d\n", iMaxPatrol);
		bPatrolCntDone=true;
	}

	//###Version2.0
	//get maximum attack paths
	if (!bAttackCntDone) {
		iMaxAttacks = 0;
		memset(szTmpPath1,0,sizeof(szTmpPath1));
		for (iCnt=1;iCnt<=MAX_ATTACK_PATH;iCnt++) {
			sprintf(szTmpPath1, "attack%d", iCnt);
			if (hX=BuildObject("npscrx",0,szTmpPath1)) {
				iMaxAttacks = iCnt;
				RemoveObject(hX);
			}
			else {
				break;
			}
		}
		TRACE1("  Attack Paths: %d\n", iMaxAttacks);
		bAttackCntDone=true;
	}

	//###Version2.0
	//get maximum MBT attack paths
	if (!bMBTCntDone) {
		iMaxMBTAttacks = 0;
		memset(szTmpPath1,0,sizeof(szTmpPath1));
		for (iCnt=1;iCnt<=MAX_MBT_PATH;iCnt++) {
			sprintf(szTmpPath1, "mbtattack%d", iCnt);
			if (hX=BuildObject("npscrx",0,szTmpPath1)) {
				iMaxMBTAttacks = iCnt;
				RemoveObject(hX);
			}
			else {
				break;
			}
		}
		TRACE1("  MBT Attack Paths: %d\n", iMaxMBTAttacks);

		//check for mbtattack path
		if (hX=BuildObject("npscrx",0,"mbtattack")) {
			bMBTAttack=true;
			RemoveObject(hX);
		}

		bMBTCntDone=true;
	}

	//###Version2.0
	//get maximum surprise path point
	if (!bSurpriseDone) {
		iMaxSurprise = 0;
		memset(szTmpPath1,0,sizeof(szTmpPath1));
		for (iCnt=1;iCnt<=MAX_SURPRISE;iCnt++) {
			sprintf(szTmpPath1, "surprise%d", iCnt);
			if (hX=BuildObject("npscrx",0,szTmpPath1)) {
				iMaxSurprise = iCnt;
				RemoveObject(hX);
			}
			else {
				break;
			}
		}
		TRACE1("  Surprise Points: %d\n", iMaxSurprise);
		bSurpriseDone=true;
	}

	//###Version2.0
	//initialize random numbers
	if (bImHosting && (!start_done) && (!bHostIsReady)) {
		time(&ltime);
		for (iX=0; iX<MAX_RDMNUMS; ++iX) {
			G66RandomNum[iX] = int(ltime % (int(GetRandomFloat(32768))));
		}
		bHostIsReady=true;
	}

	//###Version2.0
	//count to 10 before starting to allow clients time to get host data
	if(bImHosting && (!start_done) && bHostIsReady) iStartWaitCnt++;


	//###Version2.0
	//client-specific startup
	if(!bImHosting && start_done && (!bClientReady)) {
	#if defined	LOGFILE
		TRACE("\nG66 Random Numbers, Client \n");
		for (iX=0; iX<MAX_RDMNUMS; ++iX) {
			TRACE1("  G66RandomNum: %d\n", G66RandomNum[iX]);
		}
		TRACE("\n");
	#endif

	#if defined	LOGFILE
		TRACE("\n")
		TIMEPRINT;
		TRACE(" - Options Done - Finishing Setup\n\n");
	#endif

	#if defined	LOGFILE
		if (mySide==SIDE_SCION) {
			TRACE("  Computer Team is Scion \n");
		}
		else {
			TRACE("  Computer Team is ISDF \n");
		}

		if (HumanSide==SIDE_SCION) {
			TRACE("  Human Team is Scion \n\n");
		}
		else {
			TRACE("  Human Team is ISDF \n\n");
		}
	#endif

		bClientReady=true;
	}
	//end client-specific startup


	//////////////////////////
	// BEGIN STARTING SETUP
	//////////////////////////
	if (bHostIsReady && (!start_done) && (iStartWaitCnt>=10)) {

		//###Version2.0
	#if defined	LOGFILE
		TRACE("\nG66 Random Numbers, Host \n");
		for (iX=0; iX<MAX_RDMNUMS; ++iX) {
			TRACE1("  G66RandomNum: %d\n", G66RandomNum[iX]);
		}
		TRACE("\n");
	#endif

		//set initial earthquake interval
		if (G66Quakes==CFG_ON) {
			iEQInterval = time_count + ((((GetNextRdmNum(1)%5)*4) + 8)*600 + (GetNextRdmNum(2)%30)*8);
			iEQStatus=0;
		}

		strat_team=1;	//make sure this is set by this point
		//start_done=true;  need to set this later in the routine!

	#if defined	LOGFILE
		TRACE("\n")
		TIMEPRINT;
		TRACE(" - Options Done - Finishing Setup\n\n");
	#endif

	#if defined	LOGFILE
		if (mySide==SIDE_SCION) {
			TRACE("  Computer Team is Scion \n");
		}
		else {
			TRACE("  Computer Team is ISDF \n");
		}

		if (HumanSide==SIDE_SCION) {
			TRACE("  Human Team is Scion \n\n");
		}
		else {
			TRACE("  Human Team is ISDF \n\n");
		}
	#endif

		//###Version2.0
		if ((G66DifficultyLvl>CFG_NORMAL) && (mySide==SIDE_SCION) && (G66RogueAttack==CFG_ON)) bSubvertGrp = true;

		if (mySide==SIDE_SCION) { // Computer team is Scion
			enemy_reinforcement_time=enemy_reinforcement_time-iScionReinforcementAdj;
		}
		if (HumanSide==SIDE_SCION) {  //Human team is Scion
			friend_reinforcement_time=friend_reinforcement_time-iScionReinforcementAdj;
		}


		//###Version2.0
		// place jammers
		if (mySide==SIDE_SCION) {
			memset(szTmpPath1,0,sizeof(szTmpPath1));
			for (iCnt=1;iCnt<=MAX_JAMMERS;iCnt++) {
				sprintf(szTmpPath1, "jammer%d",iCnt);
				BuildObject("fbjamm",comp_team,szTmpPath1);
			}
		}

		//###Version2.0
		// place scrap fields
		if (G66RdmScrapFields==CFG_ON) {
			memset(szTmpPath1,0,sizeof(szTmpPath1));
			for (iCnt=1;iCnt<=MAX_SCRAPFLDS;iCnt++) {
				sprintf(szTmpPath1, "scrfield%d",iCnt);
				SprinkleScrap(szTmpPath1,3,3);
			}
		}
		else {
			//non-random scrap fields
			memset(szTmpPath1,0,sizeof(szTmpPath1));
			for (iCnt=1;iCnt<=MAX_SCRAPFLDS;iCnt++) {
				sprintf(szTmpPath1, "scrfield%d",iCnt);
				SprinkleScrap2(szTmpPath1,6);
			}
		}

		//###Version2.0
		// place mine fields
		if (G66CPUMineFields==CFG_ON) {
			memset(szTmpPath1,0,sizeof(szTmpPath1));
			for (iCnt=1;iCnt<=MAX_MINEFLDS;iCnt++) {
				sprintf(szTmpPath1,"minefld%d",iCnt);
				if (mySide==SIDE_SCION) ScatterMines(szTmpPath1,2,2);
				else ScatterMines(szTmpPath1,3,3);
			}
		}

		//###Version2.0
		// place killer jak herds
		if (G66RdmFauna==CFG_ON) {
			memset(szTmpPath1,0,sizeof(szTmpPath1));
			for (iCnt=1;iCnt<=MAX_JAKHERDS;iCnt++) {
				sprintf(szTmpPath1, "jakherd%d",iCnt);
				ScatterJaks(szTmpPath1,3,0);
			}
		}

		//###Version2.0
		// place rhino herds
		if (G66RdmFauna==CFG_ON) {
			memset(szTmpPath1,0,sizeof(szTmpPath1));
			for (iCnt=1;iCnt<=MAX_RHINOHERDS;iCnt++) {
				sprintf(szTmpPath1, "rhinoherd%d",iCnt);
				ScatterRhinos(szTmpPath1,2,0);
			}
		}


		//PrintConsoleMessage("About to enter SetupExtraVehicles");
		SetupExtraVehicles();

		//iStartGroup=GetFirstEmptyGroup();
		iStartGroup=0;
		SetGroup(recycler,iStartGroup);


		////////////////////////////////////////
		// Human Team starting reinforcements
		////////////////////////////////////////

		iStartGroup=1;
		hStarter=BuildStartingVehicle(strat_team,StratTeamRace,"*vturr66","*vturr66","Turret1",iStartGroup); //BZ2 1.3 BETA
		SetRandomHeadingAngle(hStarter);

		if (G66HTStartForce > CFG_LOW) {
			hStarter=BuildStartingVehicle(strat_team,StratTeamRace,"*vturr66","*vturr66","Turret2",iStartGroup); //BZ2 1.3 BETA
			SetRandomHeadingAngle(hStarter);

			hStarter=BuildStartingVehicle(strat_team,StratTeamRace,"*vturr66","*vturr66","Turret3",iStartGroup); //BZ2 1.3 BETA
			SetRandomHeadingAngle(hStarter);

			//Place scavs near Turret2 - ###Patch1.3
			memset(szBuildODF,0,sizeof(szBuildODF)); 
			if (HumanSide==SIDE_ISDF) strcpy(szBuildODF,"ivscav66m");
			else strcpy(szBuildODF,"fvscav66m");

			GetPosition(hStarter, vPosition);
			vPosition=GetPositionNear(vPosition, 20.0f, 25.0f);
			hStarter=BuildObject(szBuildODF, strat_team, vPosition);
			SetRandomHeadingAngle(hStarter);
			iStartGroup=4;
			SetGroup(hStarter,iStartGroup);
			if (G66HTStartForce > CFG_NORMAL) {
				vPosition=GetPositionNear(vPosition, 10.0f, 15.0f);
				hStarter=BuildObject(szBuildODF, strat_team, vPosition);
				SetRandomHeadingAngle(hStarter);
				SetGroup(hStarter,iStartGroup);
			}
		}

		if (G66HTStartForce > CFG_NORMAL) {
			//build scouts
			iStartGroup=2;
			for (iX=1; iX<=3; iX++) {
				memset(szBuildPath,0,sizeof(szBuildPath)); 
				sprintf(szBuildPath,"Scout%d",iX);
				hStarter=BuildStartingVehicle(strat_team,StratTeamRace,"*vscout66m","*vscout66",szBuildPath,iStartGroup); //BZ2 1.3 BETA
			}

			//build tanks
			iRnd = GetNextRdmNum(2)%4;
			if (iRnd>0) {
				iStartGroup=3;
				for (iX=1; iX<=iRnd; iX++) {
					memset(szBuildPath,0,sizeof(szBuildPath)); 
					sprintf(szBuildPath,"Tank%d",iX);
					hStarter=BuildStartingVehicle(strat_team,StratTeamRace,"*vtank66m","*vtank66",szBuildPath,iStartGroup); //BZ2 1.3 BETA
				}
			}
		}


		//###Version2.0
		// place scrap pools
		if (G66RdmScrapPools==CFG_ON) {
			memset(szTmpPath1,0,sizeof(szTmpPath1));
			memset(szTmpPath2,0,sizeof(szTmpPath2));
			memset(szTmpPath3,0,sizeof(szTmpPath3));
			
			for (iCnt=0;iCnt<MAX_SCRAPPOOLS;iCnt++) {
				sprintf(szTmpPath1, "scrpool%da",(iCnt+1));
				sprintf(szTmpPath2, "scrpool%db",(iCnt+1));
				sprintf(szTmpPath3, "scrpool%dc",(iCnt+1));
				
				iPoolSelector = GetNextRdmNum(iCnt)%3;

				switch (iPoolSelector) {
				case 1:
					if (hScrPool=BuildObject(DefaultScrapPool,0,szTmpPath2)) {
						SprinkleScrap(szTmpPath1,3,1);
						SprinkleScrap(szTmpPath3,3,1);
						break;
					}
				case 2:
					if (hScrPool=BuildObject(DefaultScrapPool,0,szTmpPath3)) {
						SprinkleScrap(szTmpPath1,3,1);
						SprinkleScrap(szTmpPath2,3,1);
						break;
					}
				default:
					if (hScrPool=BuildObject(DefaultScrapPool,0,szTmpPath1)) {
						SprinkleScrap(szTmpPath2,3,1);
						SprinkleScrap(szTmpPath3,3,1);
					}
					break;
				}

				//place a turret near the scrap pool
				if (hScrPool) {
					memset(szBuildODF,0,sizeof(szBuildODF)); 
					if (mySide==SIDE_SCION) strcpy(szBuildODF,"fvturr66");
					else strcpy(szBuildODF,"ivturr66");

					GetPosition(hScrPool, vPosition);
					vPosition=GetPositionNear(vPosition, 20.0f, 25.0f);
					hStarter=BuildObject(szBuildODF, comp_team, vPosition);
					SetRandomHeadingAngle(hStarter);

					//remove it if too near to human team unit
					hNearestEnemy=GetNearestEnemy(hStarter);
					if (GetDistance(hStarter,hNearestEnemy) < 275.0f) {
						RemoveObject(hStarter);
					}
				}
			}
		}
		else {
			//non-random scrap pools
			memset(szTmpPath1,0,sizeof(szTmpPath1));
			memset(szTmpPath2,0,sizeof(szTmpPath2));
			memset(szTmpPath3,0,sizeof(szTmpPath3));
			
			for (iCnt=0;iCnt<MAX_SCRAPPOOLS;iCnt++) {
				sprintf(szTmpPath1, "scrpool%da",(iCnt+1));
				sprintf(szTmpPath2, "scrpool%db",(iCnt+1));
				sprintf(szTmpPath3, "scrpool%dc",(iCnt+1));
				hScrPool=BuildObject(DefaultScrapPool,0,szTmpPath1);
				SprinkleScrap2(szTmpPath2,4);
				SprinkleScrap2(szTmpPath3,4);

				//place a turret near the scrap pool
				if (hScrPool) {
					memset(szBuildODF,0,sizeof(szBuildODF)); 
					if (mySide==SIDE_SCION) strcpy(szBuildODF,"fvturr66");
					else strcpy(szBuildODF,"ivturr66");

					GetPosition(hScrPool, vPosition);
					vPosition=GetPositionNear(vPosition, 20.0f, 25.0f);
					hStarter=BuildObject(szBuildODF, comp_team, vPosition);
					SetRandomHeadingAngle(hStarter);

					//remove it if too near to human team unit
					hNearestEnemy=GetNearestEnemy(hStarter);
					if (GetDistance(hStarter,hNearestEnemy) < 275.0f) {
						RemoveObject(hStarter);
					}
				}
			}
		}


		///////////////////////////////////////////
		// Computer Team starting reinforcements
		///////////////////////////////////////////
		if (G66CPUStartForce > CFG_LOW) {
			memset(szBuildODF,0,sizeof(szBuildODF)); 
			if (mySide==SIDE_SCION) strcpy(szBuildODF,"fvturr66");
			else strcpy(szBuildODF,"ivturr66");

			if (hRefTurret1 = BuildObject(szBuildODF,comp_team,"build1")) Goto(hRefTurret1,"hold1");
			if (hRefTurret2 = BuildObject(szBuildODF,comp_team,"build2")) Goto(hRefTurret2,"hold2");
			if (G66CPUStartForce > CFG_LOW) {
				if (iMaxSurprise > 0) hRefTurret3=BuildObject(szBuildODF,comp_team,"surprise1");
				else hRefTurret3=BuildObject(szBuildODF,comp_team,"build1");
				if (hRefTurret3) Goto(hRefTurret3,"hold3");
			}

			//build additional turrets
			if (G66CPUStartForce > CFG_NORMAL) {
				iRnd = GetNextRdmNum(3)%4;
				if (iRnd>0) {
					for (iX=1; iX<=iRnd; iX++) {
						memset(szBuildPath,0,sizeof(szBuildPath)); 
						sprintf(szBuildPath,"gspir%d",iX);
						if (hX = BuildObject("npscrx",0,szBuildPath)) {
							GetPosition(hX, vPosition);
							vPosition=GetPositionNear(vPosition, 20.0f, 25.0f);
							hStarter=BuildObject(szBuildODF, comp_team, vPosition);
							SetRandomHeadingAngle(hStarter);
							RemoveObject(hX);
						}
					}
				}
			}

			//build Sentries or Avengers
			memset(szBuildODF,0,sizeof(szBuildODF)); 
			if (mySide==SIDE_SCION) strcpy(szBuildODF,"fvsent66p");
			else strcpy(szBuildODF,"ivmisl66p");

			BuildObject(szBuildODF,comp_team,"SentryEnemy1");
			BuildObject(szBuildODF,comp_team,"SentryEnemy2");
			if (G66CPUStartForce > CFG_NORMAL) 
				BuildObject(szBuildODF,comp_team,"SentryEnemy3");
		}

		///////////////////////////////////////////////////
		// Place computer team Fury Tanks and Laser Pods
		///////////////////////////////////////////////////
		if (bSetPieces) {
			memset(szBuildODF,0,sizeof(szBuildODF)); 
			if (mySide==SIDE_SCION) strcpy(szBuildODF,"xvsat66");
			else strcpy(szBuildODF,"ivlsrpd66d");
			
			if (mySide==SIDE_SCION) {
				if (G66DifficultyLvl>CFG_LOW) {
					if (hSetFuryTank1=BuildObject(szBuildODF,comp_team,"FuryTank1")) {
						Patrol(hSetFuryTank1,"FuryTank1");
					}
					if (hSetFuryTank2=BuildObject(szBuildODF,comp_team,"FuryTank2")) {
						Patrol(hSetFuryTank2,"FuryTank2");
					}
					if (hSetFuryTank3=BuildObject(szBuildODF,comp_team,"FuryTank3")) {
						Patrol(hSetFuryTank3,"FuryTank3");
					}
					if (hSetFuryTank4=BuildObject(szBuildODF,comp_team,"FuryTank4")) {
						Patrol(hSetFuryTank4,"FuryTank4");
					}
				}
				if (G66DifficultyLvl>CFG_NORMAL) {
					if (hSetFuryTank5=BuildObject(szBuildODF,comp_team,"FuryTank5")) {
						Patrol(hSetFuryTank5,"FuryTank5");
					}
					if (hSetFuryTank6=BuildObject(szBuildODF,comp_team,"FuryTank6")) {
						Patrol(hSetFuryTank6,"FuryTank6");
					}
				}
			}
			else {
				if (G66DifficultyLvl>CFG_LOW) {
					if (hSetFuryTank1=BuildObject(szBuildODF,comp_team,"laserpod1b")) {
						Patrol(hSetFuryTank1,"FuryTank1");
					}
					if (hSetFuryTank1=BuildObject(szBuildODF,comp_team,"laserpod1a")) {
						Patrol(hSetFuryTank1,"FuryTank1");
					}
					if (hSetFuryTank2=BuildObject(szBuildODF,comp_team,"laserpod2b")) {
						Patrol(hSetFuryTank2,"FuryTank2");
					}
					if (hSetFuryTank2=BuildObject(szBuildODF,comp_team,"laserpod2a")) {
						Patrol(hSetFuryTank2,"FuryTank2");
					}
					if (hSetFuryTank3=BuildObject(szBuildODF,comp_team,"laserpod3b")) {
						Patrol(hSetFuryTank3,"FuryTank3");
					}
					if (hSetFuryTank3=BuildObject(szBuildODF,comp_team,"laserpod3a")) {
						Patrol(hSetFuryTank3,"FuryTank3");
					}
					if (hSetFuryTank4=BuildObject(szBuildODF,comp_team,"laserpod4b")) {
						Patrol(hSetFuryTank4,"FuryTank4");
					}
					if (hSetFuryTank4=BuildObject(szBuildODF,comp_team,"laserpod4a")) {
						Patrol(hSetFuryTank4,"FuryTank4");
					}
				}
				if (G66DifficultyLvl>CFG_NORMAL) {
					if (hSetFuryTank5=BuildObject(szBuildODF,comp_team,"laserpod5b")) {
						Patrol(hSetFuryTank5,"FuryTank5");
					}
					if (hSetFuryTank5=BuildObject(szBuildODF,comp_team,"laserpod5a")) {
						Patrol(hSetFuryTank5,"FuryTank5");
					}
					if (hSetFuryTank6=BuildObject(szBuildODF,comp_team,"laserpod6b")) {
						Patrol(hSetFuryTank6,"FuryTank6");
					}
					if (hSetFuryTank6=BuildObject(szBuildODF,comp_team,"laserpod6a")) {
						Patrol(hSetFuryTank6,"FuryTank6");
					}
				}
			}

			////////////////////////////////////////
			// Set up computer team rocket towers
			////////////////////////////////////////
			memset(szBuildODF,0,sizeof(szBuildODF)); 
			if (mySide==SIDE_SCION) strcpy(szBuildODF,"fbrspir66z");
			else {
				strcpy(szBuildODF,"ibrtow2z");
				BuildObject("ibpgup66m",comp_team,"PwrGen1");
			}

			BuildObject(szBuildODF,comp_team,"RcktTwr1");
			BuildObject(szBuildODF,comp_team,"RcktTwr2");
			if (G66DifficultyLvl>CFG_LOW) {
				BuildObject(szBuildODF,comp_team,"RcktTwr3");
				BuildObject(szBuildODF,comp_team,"RcktTwr4");
			}
			if (G66DifficultyLvl>CFG_NORMAL) {
				BuildObject(szBuildODF,comp_team,"RcktTwr5");
				BuildObject(szBuildODF,comp_team,"RcktTwr6");
			}

			////////////////////////////////////////
			// Set up computer team uber guns
			////////////////////////////////////////
			memset(szBuildODF,0,sizeof(szBuildODF)); 
			if (mySide==SIDE_SCION) strcpy(szBuildODF,"snktwr2");
			else strcpy(szBuildODF,"ibagtow66u");

			if (G66DifficultyLvl>CFG_LOW) {
				BuildObject(szBuildODF,comp_team,"ubergun1");
				BuildObject(szBuildODF,comp_team,"ubergun2");
			}
			if (G66DifficultyLvl>CFG_NORMAL) {
				BuildObject(szBuildODF,comp_team,"ubergun3");
				BuildObject(szBuildODF,comp_team,"ubergun4");
			}
			if (G66DifficultyLvl>CFG_HIGH) {
				BuildObject(szBuildODF,comp_team,"ubergun5");
				BuildObject(szBuildODF,comp_team,"ubergun6");
			}

		}

		//////////////////////////////////////
		//Set up the computer team recycler
		//////////////////////////////////////
		memset(szBuildODF,0,sizeof(szBuildODF)); 
		if (mySide==SIDE_SCION) strcpy(szBuildODF,"fvrecy_m66c");
		else strcpy(szBuildODF,"ivrecy_m66c");

		//### BZ2 1.3 BETA:
		// Build initial items for CPU team based on selections. The first
		// ODF listed is preferred, the second one really should be there
		// as a fallback

		enemy_recycler=BuildObject(szBuildODF,comp_team,"RecyclerEnemy");
		//enemy_recycler=BuildStartingVehicle(comp_team,CPUTeamRace,"*vrecycpu","*vrecy","RecyclerEnemy");
		TeamIsSetUp[comp_team]=true;
		RecyclerHandles[comp_team]=enemy_recycler;

		//////////////////////////////////////
		//Set up the computer team turrets
		//////////////////////////////////////
		//### BZ2 1.3 BETA:
		BuildStartingVehicle(comp_team,CPUTeamRace,"*vturr66","*vturr66","turretEnemy1");
		BuildStartingVehicle(comp_team,CPUTeamRace,"*vturr66","*vturr66","turretEnemy2");
		BuildStartingVehicle(comp_team,CPUTeamRace,"*vturr66","*vturr66","turretEnemy3");
		BuildStartingVehicle(comp_team,CPUTeamRace,"*vturr66","*vturr66","turretEnemy4");
		BuildStartingVehicle(comp_team,CPUTeamRace,"*vturr66","*vturr66","turretEnemy5");
		BuildStartingVehicle(comp_team,CPUTeamRace,"*vturr66","*vturr66","turretEnemy6");
		BuildStartingVehicle(comp_team,CPUTeamRace,"*vturr66","*vturr66","turretEnemy7");
		BuildStartingVehicle(comp_team,CPUTeamRace,"*vturr66","*vturr66","turretEnemy8");
		BuildStartingVehicle(comp_team,CPUTeamRace,"*vturr66","*vturr66","turretEnemy9");

		//### BZ2 1.3 BETA:
		/*
		if (compForce>0) {
			BuildStartingVehicle(comp_team,CPUTeamRace,"*bspir","*vturr","gtow2");
			BuildStartingVehicle(comp_team,CPUTeamRace,"*bspir","*vturr","gtow3");
			BuildStartingVehicle(comp_team,CPUTeamRace,"*vsent","*vscout","SentryEnemy1");
			BuildStartingVehicle(comp_team,CPUTeamRace,"*vsent","*vscout","SentryEnemy2");
		}
		if (compForce>1) {
			BuildStartingVehicle(comp_team,CPUTeamRace,"*bspir","*vturr","gtow4");
			BuildStartingVehicle(comp_team,CPUTeamRace,"*bspir","*vturr","gtow5");
			BuildStartingVehicle(comp_team,CPUTeamRace,"*vtank","*vtank","tankEnemy1");
			BuildStartingVehicle(comp_team,CPUTeamRace,"*vtank","*vtank","tankEnemy2");
			BuildStartingVehicle(comp_team,CPUTeamRace,"*vtank","*vtank","tankEnemy3");
			BuildStartingVehicle(comp_team,CPUTeamRace,"*vtank","*vtank","TankEnemy3");
			BuildStartingVehicle(comp_team,CPUTeamRace,"*vsent","*vscout","SentryEnemy3");
		}
		BuildStartingVehicle(comp_team,CPUTeamRace,"*vscav","*vscav","ScavengerEnemy");
		*/

		//////////////////////////////////////
		//Set initial AIP
		//////////////////////////////////////
		SetCPUAIPlan(mySide,HumanSide,AIPType0);

		SetScrap(comp_team,60);
		SetScrap(1,40);

		start_done=true;  //now we are really done
	}
	///////////////////////////
	// END OF STARTING SETUP
	///////////////////////////


	if (start_done) {

		//////////////////////////////////
		// Computer team reinforcements
		//////////////////////////////////
		if (time_count%enemy_reinforcement_time==0)
		{
			//AddToMessagesBox("Building Enemy Reinforcements!");
		#if defined	LOGFILE
			TIMEPRINT;
			TRACE(" - Building Computer Team reinforcements\n");
		#endif

			memset(szBuildODF,0,sizeof(szBuildODF)); 
			if (mySide==SIDE_SCION) strcpy(szBuildODF,"fvturr66");
			else strcpy(szBuildODF,"ivturr66");

			if (G66CPUStartForce > CFG_LOW) {
				if (!IsAround(hRefTurret1)) {
					if (hRefTurret1=BuildObject(szBuildODF,comp_team,"build1")) Goto(hRefTurret1,"hold1");
				}

				if (!IsAround(hRefTurret2)) {
					if (hRefTurret2=BuildObject(szBuildODF,comp_team,"build2")) Goto(hRefTurret2,"hold2");
				}

				if (G66CPUStartForce > CFG_NORMAL) {
					if (!IsAround(hRefTurret3)) {
						if (iMaxSurprise > 0) hRefTurret3=BuildObject(szBuildODF,comp_team,"surprise1");
						else hRefTurret3=BuildObject(szBuildODF,comp_team,"build1");
						if (hRefTurret3) Goto(hRefTurret3,"hold3");
					}
				}

				memset(szBuildODF,0,sizeof(szBuildODF)); 
				if (mySide==SIDE_SCION) strcpy(szBuildODF,"fvsent66p");
				else strcpy(szBuildODF,"ivmisl66p");

				BuildObject(szBuildODF,comp_team,"SentryEnemy1");
				BuildObject(szBuildODF,comp_team,"SentryEnemy2");
				if (G66CPUStartForce > CFG_NORMAL) {
					BuildObject(szBuildODF,comp_team,"SentryEnemy3");
					AddScrap(comp_team,10);
				}
			}

			//###Version2.0
			memset(szBuildPath,0,sizeof(szBuildPath)); 
			if (iMaxSurprise > 0) sprintf(szBuildPath, "surprise%d",((GetNextRdmNum(0)%iMaxSurprise)+1));
			else strcpy(szBuildPath,"build1");

			if (mySide==SIDE_SCION) { // Computer Team is Scion
			#if defined	LOGFILE
				TIMEPRINT;
				TRACE(" - Dispatching Mortar Pods and Other Reinforcements \n");
				TRACE1(" - Dispatching from %s\n", szBuildPath);
			#endif
				if (hRcktPod=BuildObject("fvmpod66m",comp_team,szBuildPath)) {
					char SupportODF[16];
					memset(SupportODF,0,sizeof(SupportODF)); 

					if (iGameState == GS_SIEGE) {
						if (GetNextRdmNum(0)%2 == 0) Goto(hRcktPod,"hold1");
						else Goto(hRcktPod,"hold2");
					}
					else {
						if (GetNextRdmNum(0)%2 == 0) Goto(hRcktPod,"hold3");
						else Goto(hRcktPod,"hold4");
					}

					if ((iGameState == GS_EARLY_GAME) 
						|| (iGameState == GS_MIDDLE_GAME)) 
						strcpy(SupportODF,"fvsent");
					else 
						strcpy(SupportODF,"fvltank66m");

					if (hSupport=BuildObject(SupportODF,comp_team,szBuildPath)) Defend2(hSupport,hRcktPod);
					if (hSupport=BuildObject(SupportODF,comp_team,szBuildPath)) Defend2(hSupport,hRcktPod);
				}
			}
			else { // Computer Team is ISDF
			#if defined	LOGFILE
				TIMEPRINT;
				TRACE(" - Dispatching Interceptors \n");
				LogOdfName(h);
			#endif
				hTarget = SelectTarget(GET_BASE);
				for (iX=0; iX<3; ++iX) {
					if (hAttacker=BuildObject("ivintc",comp_team,szBuildPath)) {
						Attack(hAttacker,hTarget);
					}
				}
			}
		}


		/////////////////////////
		// Count human players
		/////////////////////////
		if ((time_count%101)==0) { // Evaluate this every 10.1 seconds
			NumHumans=CountPlayers();
		}


		// Computer Team scrap boost
		int iSBcheckInt = iSBinterval-((NumHumans-1)*5);
		if (iSBcheckInt<45) iSBcheckInt = 45;
		if ((time_count%iSBcheckInt)==0) {	//###Patch1.3
			if (mySide==SIDE_SCION) { //Scion
				AddScrap(comp_team,15);
				AddScrap(comp_team,((G66CPUScrapBoost*5)+(G66CPUScrapBoost*(NumHumans*3))));
				if ((iGameState == GS_SIEGE) 
					|| (iGameState == GS_END_GAME)) 
					AddScrap(comp_team,(G66CPUScrapBoost*15));
			}
			else {	//ISDF
				AddScrap(comp_team,12);
				AddScrap(comp_team,((G66CPUScrapBoost*4)+(G66CPUScrapBoost*(NumHumans*3))));
				if ((iGameState == GS_SIEGE) 
					|| (iGameState == GS_END_GAME)) 
					AddScrap(comp_team,(G66CPUScrapBoost*12));
			}
		}


		/*
		//@@@human reinforcements
		if (time_count%friend_reinforcement_time==0)
		{
			//AddToMessagesBox("Building Friendly Reinforcements!");
		#if defined	LOGFILE
			TIMEPRINT;
			TRACE(" - Building Human Team reinforcements\n");
		#endif
  			memset(szBuildODF,0,sizeof(szBuildODF)); 
			if (HumanSide==SIDE_ISDF) strcpy(szBuildODF,"ivturr66");
			else strcpy(szBuildODF,"fvturr66");

			BuildObject(szBuildODF,strat_team,"Turret1");
			BuildObject(szBuildODF,strat_team,"Turret2");
			BuildObject(szBuildODF,strat_team,"Turret3");

  			memset(szBuildODF,0,sizeof(szBuildODF)); 
			if (HumanSide==SIDE_ISDF) strcpy(szBuildODF,"ivscout66");
			else strcpy(szBuildODF,"fvscout");
  
			BuildObject(szBuildODF,strat_team,"Scout1");
			BuildObject(szBuildODF,strat_team,"Scout2");
			BuildObject(szBuildODF,strat_team,"Scout3");

  			memset(szBuildODF,0,sizeof(szBuildODF)); 
			if (HumanSide==SIDE_ISDF) strcpy(szBuildODF,"ivtank66");
			else strcpy(szBuildODF,"fvtank66");

			BuildObject(szBuildODF,strat_team,"Tank1");
			BuildObject(szBuildODF,strat_team,"Tank2");
			BuildObject(szBuildODF,strat_team,"Tank3");
		}
		*/


		//dispatch bomber at intervals
		if (mySide==SIDE_ISDF) {
			if ((IsAround(hBomber)) && (time_count==iBomberAttackInterval)) { 
				if ((iGameState == GS_SIEGE) || (iGameState == GS_END_GAME) || (iGameState == GS_ASSAULT)) {
					hTarget = SelectTarget(GET_BASE);
					iBomberAttackInterval = time_count + ((GetNextRdmNum(2)%7 + iBaseBomberInterval)*300 + (GetNextRdmNum(3)%30)*10);
				} else {
					hTarget = SelectTarget(GET_ANY);
					iBomberAttackInterval = time_count + ((GetNextRdmNum(2)%7 + iBaseBomberInterval)*600 + (GetNextRdmNum(3)%30)*10);
				}
				Attack(hBomber,hTarget);
				//AddToMessagesBox("Bomber Attack!");
			}
		}
	} //start done


	//### BZ2 1.3 BETA:
	// Unified code to determine closest enemy handle, distance to CPU
	// recycler or factory (if recy dead)
	Handle ClosestEnemy = 0;
	float ClosestEnemyDist = 1e30f; // big distance!
		
	// Find nearest enemy to recycler/factory (in that order)
	Handle RecyH = GetObjectByTeamSlot(comp_team,DLL_TEAM_SLOT_RECYCLER);
	if(RecyH) {
		ClosestEnemy=GetNearestEnemy(RecyH);
		
		if(ClosestEnemy != 0) {
			char ODFName[32];
			memset(ODFName,0,sizeof(ODFName)); // Do this *before*every* call like this
			if(IsOdf(ClosestEnemy,ODFName)) {
				// unit exists. Check skipping race name, and any suffix
				if(strnicmp(ODFName+1,"vscav",5) == 0)
					ClosestEnemy = 0;
			} // IsOdf worked
		} // ClosestEnemy exists
	} // recycler exists

	if(ClosestEnemy != 0) {
		// RecyH must be not-0 to get in here, see above.
		ClosestEnemyDist = GetDistance(ClosestEnemy,RecyH);
	}
	else {
		// Recyler doesn't exist, or closest to recycler is a scav. Check
		// around factory
		ClosestEnemy = 0; // redundant, but makes logic easier to follow
		Handle FactoryH = GetObjectByTeamSlot(comp_team,DLL_TEAM_SLOT_FACTORY);
		if(FactoryH) {
			ClosestEnemy=GetNearestEnemy(FactoryH);

			if(ClosestEnemy != 0) {
				char ODFName[32];
				memset(ODFName,0,sizeof(ODFName)); // Do this *before*every* call like this
				if(IsOdf(ClosestEnemy,ODFName)) {
					// unit exists. Check skipping race name, and any suffix
					if(strnicmp(ODFName+1,"vscav",5) == 0)
						ClosestEnemy = 0;
				} // IsOdf worked
			} // ClosestEnemy exists
		} // FactoryH exists

		if(ClosestEnemy != 0) {
			// RecyH must be not-0 to get in here, see above.
			ClosestEnemyDist = GetDistance(ClosestEnemy,FactoryH);
		} // Have ClosestEnemy
	} // Factory check


	//////////////////////
	// AIP switch logic
	//////////////////////
	if (start_done) {
		if (iGameState != GS_END_GAME) {
			///////////////////////////////
			//IS RECYCLER STILL ALIVE?
			///////////////////////////////
			if (IsAround(enemy_recycler)) {
				hSiegeUnit=enemy_recycler;
			}
			else {
				////////////////////////////
				//SWITCH TO ENDGAME AIP FILE
				////////////////////////////
				hSiegeUnit=GetObjectByTeamSlot(comp_team,DLL_TEAM_SLOT_FACTORY);
				if (hSiegeUnit!=NULL) {
					iGameState = GS_END_GAME;

				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Switching to Endgame AIP\n");
				#endif
					DispatchLeaderUnits(GET_BASE);	//###Version2.0
					DispatchSupportUnits(GET_BASE);	//###Version2.0
					DispatchSurplus(GET_BASE);		//###Version2.0
					SetCPUAIPlan(mySide,HumanSide,AIPTypeE);

					//set interval for attacking assault units
					iContraInterval = time_count + BASE_CONTRA_INT + (GetNextRdmNum(0)%CONTRA_INT_STEP);

					//###Version2.0
					//dispatch reinforcements
					if (mySide==SIDE_SCION) BuildObject("fvcons66c",comp_team,"build1");
					else BuildObject("ivcons66c",comp_team,"build1");

					if (mySide==SIDE_SCION) BuildObject("fvscav66c",comp_team,"build2");
					else BuildObject("ivscav66c",comp_team,"build2");

					if (mySide==SIDE_SCION) BuildObject("fvserv",comp_team,"holdserv");
					else BuildObject("ivserv",comp_team,"holdserv");

					if (have_tech) {
						if (iMaxSurprise > 0) {
							if (mySide==SIDE_SCION) hAttacker=BuildObject("fvatank66",comp_team,"surprise1");
							else hAttacker=BuildObject("ivwalk",comp_team,"surprise1");
						}
						else {
							if (mySide==SIDE_SCION) hAttacker=BuildObject("fvatank66",comp_team,"build1");
							else hAttacker=BuildObject("ivwalk",comp_team,"build1");
						}
						if (hAttacker) {
							Goto(hAttacker,"hold1");
							AddSurplusUnit(hAttacker);
						}
						if (iMaxSurprise > 0) {
							if (mySide==SIDE_SCION) hAttacker=BuildObject("fvatank66",comp_team,"surprise1");
							else hAttacker=BuildObject("ivwalk",comp_team,"surprise1");
						}
						else {
							if (mySide==SIDE_SCION) hAttacker=BuildObject("fvatank66",comp_team,"build1");
							else hAttacker=BuildObject("ivwalk",comp_team,"build1");
						}
						if (hAttacker) {
							Goto(hAttacker,"hold2");
							AddSurplusUnit(hAttacker);
						}
					}

					for (iX=0; iX<4; ++iX) {
						if (iMaxSurprise > 0) {
							if (mySide==SIDE_SCION) hAttacker=BuildObject("fvtank66",comp_team,"surprise1");
							else hAttacker=BuildObject("ivtank66",comp_team,"surprise1");
						}
						else {
							if (mySide==SIDE_SCION) hAttacker=BuildObject("fvtank66",comp_team,"build1");
							else hAttacker=BuildObject("ivtank66",comp_team,"build1");
						}
						if (hAttacker) {
							AddSurplusUnit(hAttacker);
							if (iMaxPatrol>0) Patrol(hAttacker,"patrol1");
							else {
								//attack nearest enemy
								hTarget=GetNearestEnemy(hAttacker);
								Attack(hAttacker, hNearestEnemy);
							}
						}
					}

					//if isdf, dispatch the bomber immediately, if it exists
					//reset the bomber interval at half normal
					if ((mySide==SIDE_ISDF) && (IsAround(hBomber))) { //ISDF
						hTarget = SelectTarget(GET_BASE);
						Attack(hBomber,hTarget);
						iBomberAttackInterval = time_count + ((GetNextRdmNum(0)%7 + iBaseBomberInterval)*300 + (GetNextRdmNum(1)%30)*10);
					}
				}
			}
		}

		if (iGameState != GS_END_GAME) {
			if (iGameState == GS_SIEGE) {
				///////////////////////////////
				//IS THE SIEGE OVER?
				///////////////////////////////
				if((ClosestEnemy) && (ClosestEnemyDist > fSiegeDistance)) { // under siege, ### BZ2 1.3 BETA, NB
					if (((mySide==SIDE_SCION) 
							&& (have_armory && have_service && have_tech)) 
						|| ((mySide==SIDE_ISDF) 
							&& (have_armory && have_service && have_tech 
							&& have_bbay && have_train))) {

						if (!IsAround(recycler)) {
							/////////////////////////////////
							//SWITCH TO COUP-DE-GRAS AIP FILE
							/////////////////////////////////
							DispatchLeaderUnits(GET_BASE);	//###Version2.0
							DispatchSupportUnits(GET_BASE);	//###Version2.0
							DispatchSurplus(GET_BASE);		//###Version2.0

						#if defined	LOGFILE
							TIMEPRINT;
							TRACE(" - Switching to Cous de Gras AIP following Siege\n");
						#endif
							iGameState = GS_COUP_DEGRAS;
							SetCPUAIPlan(mySide,HumanSide,AIPTypeC);
						}
						else {
							//////////////////////////////
							//SWITCH TO LATE-GAME AIP FILE
							//////////////////////////////
							DispatchLeaderUnits(GET_BASE);	//###Version2.0
							DispatchSupportUnits(GET_BASE);	//###Version2.0
							DispatchSurplus(GET_BASE);		//###Version2.0

						#if defined	LOGFILE
							TIMEPRINT;
							TRACE(" - Switching to Late-game AIP following Siege\n");
						#endif
							iGameState = GS_LATE_GAME;
							SetCPUAIPlan(mySide,HumanSide,AIPTypeL);
						}
					}

					else if (((mySide==SIDE_SCION) && (have_armory || have_tech)) 
						|| ((mySide==SIDE_ISDF) && (have_tech || have_train))) {
						//////////////////////////////
						//SWITCH TO MIDDLE-GAME AIP FILE
						//////////////////////////////
						iGameState = GS_MIDDLE_GAME;

					#if defined	LOGFILE
						TIMEPRINT;
						TRACE(" - Switching to Middle-game AIP following Siege\n");
					#endif
						if (G66EarlyAIP<2) {
							SetCPUAIPlan(mySide,HumanSide,AIPTypeX);	//###Version2.0
						}
						else {
							SetCPUAIPlan(mySide,HumanSide,AIPTypeY);	//###Version2.0
						}
					}

					else {
						//////////////////////////////
						//SWITCH TO EARLY-GAME AIP FILE
						//////////////////////////////
						iGameState = GS_EARLY_GAME;

					#if defined	LOGFILE
						TIMEPRINT;
						TRACE(" - Switching to Early-game AIP following Siege\n");
					#endif
						SelectEarlyAIP(0);	//###Version2.0
					}

					//release patroling lead units
					for (iX=0; iX<MAX_LEAD_UNITS; ++iX) {
						iLeadptrX = *(iLeadptr + iX);
						iLeadptrY = iLeadptrX + 1;
						if (*iLeadptrX==NULL) {
							break;
						}
						else if (*iLeadptrY==LEADER_PATROLING) {
							if (IsAround(*iLeadptrX)) {
								//leader is awaiting dispatch
								*iLeadptrY=LEADER_HOLDING;
							}
						}
					}

					//send first three service units to nearest leader
					for (iX=0; iX<3; ++iX) {
						iServiceptrX = *(iServiceptr+iX);
						if (*iServiceptrX==NULL) {
							break;
						}
						else {
							ServiceNearestLeader(iServiceptrX);
						}
					}

				}
			}  //end siege
			
			//else if (iGameState != GS_SIEGE) {
			else {
				///////////////////////////////
				//CHECK FOR SIEGE
				///////////////////////////////
				if((ClosestEnemy) && (ClosestEnemyDist < fSiegeDistance)) { // under siege, ### BZ2 1.3 BETA, NB
					//AddToMessagesBox("Enemy near - counting");
					siege_counter++;
				} 
				else {
					//AddToMessagesBox("No enemy near");
					siege_counter=0;
				}
				if (siege_counter > iSiegeDelay) { // 45 sec, if we don't change the sim rate :-), ### BZ2 1.3 BETA, NB
					///////////////////////////////
					//SWITCH TO ANTI-SIEGE AIP FILE
					///////////////////////////////
					iGameState = GS_SIEGE;

					//AddToMessagesBox("Switching to Siege AIP");
				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Switching to Siege AIP\n");
				#endif
					DispatchLeaderUnits(GET_BASE);	//###Version2.0
					DispatchSupportUnits(GET_BASE);	//###Version2.0
					DispatchSurplus(GET_BASE);		//###Version2.0
					SetCPUAIPlan(mySide,HumanSide,AIPTypeS);

					//set interval for attacking assault units
					iContraInterval = time_count + BASE_CONTRA_INT + (GetNextRdmNum(0)%CONTRA_INT_STEP);

					//###Version2.0
					//dispatch reinforcements
					if (have_tech) {
						if (iMaxSurprise > 0) {
							if (mySide==SIDE_SCION) hAttacker=BuildObject("fvatank66",comp_team,"surprise1");
							else hAttacker=BuildObject("ivwalk",comp_team,"surprise1");
						}
						else {
							if (mySide==SIDE_SCION) hAttacker=BuildObject("fvatank66",comp_team,"build1");
							else hAttacker=BuildObject("ivwalk",comp_team,"build1");
						}
						if (hAttacker) {
							Goto(hAttacker,"hold1");
							AddSurplusUnit(hAttacker);
						}

						if (iMaxSurprise > 0) {
							if (mySide==SIDE_SCION) hAttacker=BuildObject("fvatank66",comp_team,"surprise1");
							else hAttacker=BuildObject("ivwalk",comp_team,"surprise1");
						}
						else {
							if (mySide==SIDE_SCION) hAttacker=BuildObject("fvatank66",comp_team,"build1");
							else hAttacker=BuildObject("ivwalk",comp_team,"build1");
						}
						if (hAttacker) {
							Goto(hAttacker,"hold2");
							AddSurplusUnit(hAttacker);
						}
					}

					for (iX=0; iX<4; ++iX) {
						if (iMaxSurprise > 0) {
							if (mySide==SIDE_SCION) hAttacker=BuildObject("fvtank66",comp_team,"surprise1");
							else hAttacker=BuildObject("ivtank66",comp_team,"surprise1");
						}
						else {
							if (mySide==SIDE_SCION) hAttacker=BuildObject("fvtank66",comp_team,"build1");
							else hAttacker=BuildObject("ivtank66",comp_team,"build1");
						}
						if (hAttacker) {
							AddSurplusUnit(hAttacker);
							if (iMaxPatrol>0) Patrol(hAttacker,"patrol1");
							else {
								//attack nearest enemy
								hTarget=GetNearestEnemy(hAttacker);
								Attack(hAttacker, hNearestEnemy);
							}
						}
					}

					//if isdf, dispatch the bomber immediately, if it exists
					//reset the bomber interval at half normal
					if ((mySide==SIDE_ISDF) && (IsAround(hBomber))) { //ISDF
						hTarget = SelectTarget(GET_BASE);
						Attack(hBomber,hTarget);
						iBomberAttackInterval = time_count + ((GetNextRdmNum(1)%7 + iBaseBomberInterval)*300 + (GetNextRdmNum(2)%30)*10);
					}

					//set idle leaders to patrol base
					for (iX=0; iX<MAX_LEAD_UNITS; ++iX) {
						iLeadptrX = *(iLeadptr + iX);
						iLeadptrY = iLeadptrX + 1;
						if (*iLeadptrX==NULL) {
							break;
						}
						else if ((*iLeadptrY==NULL) || (*iLeadptrY==LEADER_IDLE) || (*iLeadptrY==LEADER_HOLDING)) {
							if (IsAround(*iLeadptrX)) {
								//leader is patrolling
								*iLeadptrY=LEADER_PATROLING;
								if (IsOdfTypeFormat(*iLeadptrX,"vtank",GET_CFG)) {
									if (iMaxPatrol>0) Patrol(*iLeadptrX,"patrol1");
									else {
										//attack nearest enemy
										hTarget=GetNearestEnemy(hAttacker);
										Attack(hAttacker, hNearestEnemy);
										*iLeadptrY=LEADER_ATTACKING;
									}
								}
								else {
									if ((GetNextRdmNum(iX)%2)==0) Goto(*iLeadptrX,"hold1");
									else Goto(*iLeadptrX,"hold2");
								}
							}
						}
					}

					//send first three service units to recycler or factory
					for (iX=0; iX<3; ++iX) {
						iServiceptrX = *(iServiceptr+iX);
						if (*iServiceptrX==NULL) {
							break;
						}
						else {
							Follow(*iServiceptrX, hSiegeUnit);
						}
					}
				}
			}  //end NOT siege

			if (iGameState != GS_SIEGE) {
				///////////////////////////////
				//IS ASSAULT APPARENT?
				///////////////////////////////
				if ((iGameState != GS_ASSAULT) 
					&& ((assault_counter>=iAAThreshold)
					|| (assault_counter2>=iAAThreshold2))) {
					/////////////////////////////////
					//SWITCH TO ANTI-ASSAULT AIP FILE
					/////////////////////////////////
					iGameState = GS_ASSAULT;

					//AddToMessagesBox("Switching to Anti-Assault AIP");
				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Switching to Anti-assault AIP\n");
				#endif
					DispatchLeaderUnits(GET_BASE);	//###Version2.0
					DispatchSupportUnits(GET_BASE);	//###Version2.0
					DispatchSurplus(GET_BASE);		//###Version2.0
					SetCPUAIPlan(mySide,HumanSide,AIPTypeA);

					//set interval for attacking assault units
					iContraInterval = time_count + BASE_CONTRA_INT + (GetNextRdmNum(1)%CONTRA_INT_STEP);
				} 
			}

			if (((iGameState == GS_LATE_GAME)) && (!IsAround(recycler))) {
				/////////////////////////////////
				//SWITCH TO COUP-DE-GRAS AIP FILE
				/////////////////////////////////
				DispatchLeaderUnits(GET_BASE);	//###Version2.0
				DispatchSupportUnits(GET_BASE);	//###Version2.0
				DispatchSurplus(GET_BASE);		//###Version2.0

			#if defined	LOGFILE
				TIMEPRINT;
				TRACE(" - Switching to Cous de Gras AIP following Late-game\n");
			#endif
				iGameState = GS_COUP_DEGRAS;
				SetCPUAIPlan(mySide,HumanSide,AIPTypeC);
			}
			
			if (iGameState == GS_MIDDLE_GAME) {
				if (((mySide==SIDE_SCION) 
						&& (have_armory && have_service && have_tech)) 
					|| ((mySide==SIDE_ISDF) 
						&& (have_armory && have_service && have_tech 
						&& have_bbay && have_train))) {

					if (!IsAround(recycler)) {
						/////////////////////////////////
						//SWITCH TO COUP-DE-GRAS AIP FILE
						/////////////////////////////////
						DispatchLeaderUnits(GET_BASE);	//###Version2.0
						DispatchSupportUnits(GET_BASE);	//###Version2.0
						DispatchSurplus(GET_BASE);		//###Version2.0

					#if defined	LOGFILE
						TIMEPRINT;
						TRACE(" - Switching to Cous de Gras AIP following Siege\n");
					#endif
						iGameState = GS_COUP_DEGRAS;
						SetCPUAIPlan(mySide,HumanSide,AIPTypeC);
					}
					else {
						//////////////////////////////
						//SWITCH TO LATE-GAME AIP FILE
						//////////////////////////////
						DispatchLeaderUnits(GET_BASE);	//###Version2.0
						DispatchSupportUnits(GET_BASE);	//###Version2.0
						DispatchSurplus(GET_BASE);		//###Version2.0

					#if defined	LOGFILE
						TIMEPRINT;
						TRACE(" - Switching to Late-game AIP\n");
					#endif
						iGameState = GS_LATE_GAME;
						SetCPUAIPlan(mySide,HumanSide,AIPTypeL);
					}
				}
			}

			if (iGameState == GS_EARLY_GAME) {
				if (((mySide==SIDE_SCION) && (have_armory || have_tech)) 
					|| ((mySide==SIDE_ISDF) && (have_tech || have_train))) {
					//////////////////////////////
					//SWITCH TO MIDDLE-GAME AIP FILE
					//////////////////////////////
					iGameState = GS_MIDDLE_GAME;

				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Switching to Middle-game AIP\n");
				#endif
					if (G66EarlyAIP<2) {
						SetCPUAIPlan(mySide,HumanSide,AIPTypeX);	//###Version2.0
					}
					else {
						SetCPUAIPlan(mySide,HumanSide,AIPTypeY);	//###Version2.0
					}
				}
			}

			//if ((iGameState == GS_ASSAULT) && (assault_counter<3)) {
			if ((iGameState == GS_ASSAULT) 
				&& ((assault_counter<iAAThreshold)
				&& (assault_counter2<iAAThreshold2))) {
				///////////////////////////////
				//ASSAULT IS OVER
				///////////////////////////////
				if (((mySide==SIDE_SCION) 
						&& (have_armory && have_service && have_tech)) 
					|| ((mySide==SIDE_ISDF) 
						&& (have_armory && have_service && have_tech 
						&& have_bbay && have_train))) {

					if (!IsAround(recycler)) {
						/////////////////////////////////
						//SWITCH TO COUP-DE-GRAS AIP FILE
						/////////////////////////////////
						DispatchLeaderUnits(GET_BASE);	//###Version2.0
						DispatchSupportUnits(GET_BASE);	//###Version2.0
						DispatchSurplus(GET_BASE);		//###Version2.0

					#if defined	LOGFILE
						TIMEPRINT;
						TRACE(" - Switching to Cous de Gras AIP following Assault\n");
					#endif
						iGameState = GS_COUP_DEGRAS;
						SetCPUAIPlan(mySide,HumanSide,AIPTypeC);
					}
					else {
						//////////////////////////////
						//SWITCH TO LATE-GAME AIP FILE
						//////////////////////////////
						DispatchLeaderUnits(GET_BASE);	//###Version2.0
						DispatchSupportUnits(GET_BASE);	//###Version2.0
						DispatchSurplus(GET_BASE);		//###Version2.0

					#if defined	LOGFILE
						TIMEPRINT;
						TRACE(" - Switching to Late-game AIP following Assault\n");
					#endif
						iGameState = GS_LATE_GAME;
						SetCPUAIPlan(mySide,HumanSide,AIPTypeL);
					}
				}

				else if (((mySide==SIDE_SCION) && (have_armory || have_tech)) 
					|| ((mySide==SIDE_ISDF) && (have_tech || have_train))) {
					//////////////////////////////
					//SWITCH TO MIDDLE-GAME AIP FILE
					//////////////////////////////
					iGameState = GS_MIDDLE_GAME;

				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Switching to Middle-game AIP following Assault\n");
				#endif
					if (G66EarlyAIP<2) {
						SetCPUAIPlan(mySide,HumanSide,AIPTypeX);	//###Version2.0
					}
					else {
						SetCPUAIPlan(mySide,HumanSide,AIPTypeY);	//###Version2.0
					}
				}

				else {
					//////////////////////////////
					//SWITCH TO EARLY-GAME AIP FILE
					//////////////////////////////
					iGameState = GS_EARLY_GAME;

  				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Switching to Early-game AIP following Assault\n");
				#endif
					SelectEarlyAIP(0);	//###Version2.0
				}
			}

		} //end NOT endgame
	} //start done

	TestObjectives();
//#endif
}


EjectKillRetCodes instantMission::PlayerEjected(void)
{
	return DoEjectPilot;

}


EjectKillRetCodes instantMission::PlayerKilled(int KillersHandle)
{
	return DoEjectPilot;  // Game over, man.
}


//###Patch1.4
// Function by BS-er
/*
char* instantMission::RaceOdf(char Race, char* EndString)
{
	sprintf(TempODFName, "%c%s", Race, EndString);
	return TempODFName;
}
*/


//###Patch1.4
// Function by BS-er
/*
bool instantMission::IsType (Handle h, char* EndString)
{
	return IsOdf(h,RaceOdf(GetRace(h), EndString));
}
*/


//###Version2.0
// for BZ2 v13b44+ per NM
bool instantMission::IsOdfFormat (Handle h, char* OdfString, int Format)
{
	bool bIsOdfFormat;
	char ODFName[32]; // at *least* 20 characters long.
	char tmpName[32];
	//char * pch;

	bIsOdfFormat = false;
	memset(ODFName,0,sizeof(ODFName)); // Do this *before*every* call 
	memset(tmpName,0,sizeof(tmpName)); // Do this *before*every* call 

	switch (Format) {
	case GET_CFG:
		ODFName[0] = 0x00; 	//get the 'cfg' field of the object class
		break;
	case GET_NAME:
		ODFName[0] = 0x01; 	//get the 'odf' field of the object class
		break;
	case GET_GCFG:
		ODFName[0] = 0x02; 	//get the 'gCfg' field of the object class
		break;
	default:
		ODFName[0] = 0x01; 	//get the 'odf' field of the object class
		break;
	}

	if (IsOdf(h,ODFName)) {
	//#if defined	LOGFILE
	//	TIMEPRINT;
	//	TRACE1(" - IsOdfFormat Format   : %d\n",Format);
	//	TRACE1(" - IsOdfFormat ODFName  : %s\n",ODFName);
	//	TRACE1(" - IsOdfFormat OdfString: %s\n",OdfString);
	//#endif
		if (Format==GET_NAME) {
			//pch = strtok(ODFName,".");
			char *DotPtr=strchr(ODFName,'.');
			if(DotPtr) *DotPtr = '\0';
		}
		strcpy(tmpName,ODFName);
		if (Format==GET_NAME) {
			if ((strlen(tmpName))==(strlen(OdfString))) {
				if (strnicmp(tmpName,OdfString,strlen(OdfString)) == 0) {
					bIsOdfFormat = true;
				}
			}
		}
		else {
			if (strnicmp(tmpName,OdfString,strlen(OdfString)) == 0) {
				bIsOdfFormat = true;
			}
		}
	}

	return bIsOdfFormat;
}


//###Version2.0
// for BZ2 v13b44+ per NM
bool instantMission::IsOdfTypeFormat (Handle h, char* EndString, int Format)
{
	bool bIsOdfType;
	char ODFName[32]; // at *least* 20 characters long.
	char tmpName[32];
	//char * pch;

	bIsOdfType = false;
	memset(ODFName,0,sizeof(ODFName)); // Do this *before*every* call 
	memset(tmpName,0,sizeof(tmpName)); // Do this *before*every* call 

	switch (Format) {
	case GET_CFG:
		ODFName[0] = 0x00; 	//get the 'cfg' field of the object class
		break;
	case GET_NAME:
		ODFName[0] = 0x01; 	//get the 'odf' field of the object class
		break;
	case GET_GCFG:
		ODFName[0] = 0x02; 	//get the 'gCfg' field of the object class
		break;
	default:
		ODFName[0] = 0x01; 	//get the 'odf' field of the object class
		break;
	}
	
	if (IsOdf(h,ODFName)) {
	//#if defined	LOGFILE
	//	TIMEPRINT;
	//	TRACE1(" - IsOdfFormat Format   : %d\n",Format);
	//	TRACE1(" - IsOdfTypeFormat ODFName  : %s\n",ODFName);
	//	TRACE1(" - IsOdfTypeFormat EndString: %s\n",EndString);
	//#endif
		if (Format==GET_NAME) {
			//pch = strtok(ODFName,".");
			char *DotPtr=strchr(ODFName,'.');
			if(DotPtr) *DotPtr = '\0';
		}
		strcpy(tmpName,ODFName);
		if (Format==GET_NAME) {
			if ((strlen(tmpName))==(strlen(EndString)+1)) {
				if (strnicmp(tmpName+1,EndString,strlen(EndString)) == 0) {
					bIsOdfType = true;
				}
			}
		}
		else {
			if (strnicmp(tmpName+1,EndString,strlen(EndString)) == 0) {
				bIsOdfType = true;
			}
		}
	}

	return bIsOdfType;
}


//###Version2.0
void instantMission::AddSurplusUnit(Handle h)
{
	int iX;
	for (iX=0; iX<MAX_SURPLUS_UNITS; ++iX) {
		if (*(iSurplusptr+iX)==NULL) {
			*(iSurplusptr+iX)=h;
		#if defined	LOGFILE
			TIMEPRINT;
			TRACE(" - Tracking Surplus Unit \n");
			LogOdfName(*(iSurplusptr+iX));
		#endif
			break;
		}
	}
	if (iX>=MAX_SURPLUS_UNITS) {
	#if defined	LOGFILE
		TIMEPRINT;
		TRACE(" - Surplus Array Full, Unit Will Be Removed \n");
	#endif
		QueueDeleteUnit(h);			//###Version2.0
		//RemoveObject(h);			//###Patch1.5
	}
}


//###Version2.0
void instantMission::QueueDeleteUnit(Handle h)
{
	int iX;
	for (iX=0; iX<MAX_DELETE_UNITS; ++iX) {
		if (*(iDeleteptr+iX)==NULL) {
			*(iDeleteptr+iX)=h;
			break;
		}
	}
	if (iX>=MAX_DELETE_UNITS) {	//###Patch1.5
	#if defined	LOGFILE
		TIMEPRINT;
		TRACE(" - Delete Array Full, INCREASE CAPACITY! \n");
	#endif
	}
}


//###Version2.0
bool instantMission::IsPatrolUnit(Handle h)
{
	bool bIsPatrolUnit = false;
	char ODFName[32]; // at *least* 20 characters long.
	memset(ODFName,0,sizeof(ODFName)); // Do this *before*every* call 
	ODFName[0] = 0x01; 	//get the 'odf' field of the object class
	if (IsOdf(h,ODFName)) {
	//#if defined	LOGFILE
	//	TIMEPRINT;
	//	TRACE1(" - Is Patrol Unit: %s \n",ODFName);
	//#endif
		if (strstr(ODFName,"66p") != NULL) {
			bIsPatrolUnit = true;
		}
	}
	return bIsPatrolUnit;
}


//###Version2.0
bool instantMission::IsSupportUnit(Handle h)
{
	bool bIsSupportUnit = false;
	char ODFName[32]; // at *least* 20 characters long.
	memset(ODFName,0,sizeof(ODFName)); // Do this *before*every* call 
	ODFName[0] = 0x01; 	//get the 'odf' field of the object class
	if (IsOdf(h,ODFName)) {
	//#if defined	LOGFILE
	//	TIMEPRINT;
	//	TRACE1(" - Is Support Unit: %s \n", ODFName);
	//#endif
		if (strstr(ODFName,"66s") != NULL) {
			bIsSupportUnit = true;
		}
	}
	return bIsSupportUnit;
}


//###Version2.0
bool instantMission::IsLeaderUnit(Handle h)
{
	bool bIsLeaderUnit = false;
	char ODFName[32]; // at *least* 20 characters long.
	memset(ODFName,0,sizeof(ODFName)); // Do this *before*every* call 
	ODFName[0] = 0x01; 	//get the 'odf' field of the object class
	if (IsOdf(h,ODFName)) {
	//#if defined	LOGFILE
	//	TIMEPRINT;
	//	TRACE1(" - Is Leader Unit: %s \n", ODFName);
	//#endif
		if ((strstr(ODFName,"66a") != NULL) 
			|| (strstr(ODFName,"66x") != NULL)) {
			bIsLeaderUnit = true;
		}
	}
	return bIsLeaderUnit;
}


//###Version2.0
bool instantMission::IsSkillUnit(Handle h)
{
	if ((IsOdfTypeFormat(h,"vscout",GET_CFG)) 
		|| (IsOdfTypeFormat(h,"vtank",GET_CFG))
		|| (IsOdfTypeFormat(h,"vsent",GET_CFG))
		|| (IsOdfTypeFormat(h,"vwalk",GET_CFG))
		|| (IsOdfTypeFormat(h,"vatank",GET_CFG))
		|| (IsOdfTypeFormat(h,"vturr",GET_CFG))
		|| (IsOdfTypeFormat(h,"vltank",GET_CFG))	//###Version2.0
		|| (IsOdfFormat(h,"ivmbike",GET_CFG))
		|| (IsOdfFormat(h,"ivmisl",GET_CFG))
		|| (IsOdfFormat(h,"ivrckt",GET_CFG))
		|| (IsOdfFormat(h,"fvarch",GET_CFG))
		|| (IsOdfFormat(h,"fbspir",GET_CFG)) 
		|| (IsOdfFormat(h,"ibgtow",GET_CFG))) {
		
		return true;
	}
	else {
		return false;
	}
}


//###Version2.0
int instantMission::GetNextRdmNum (int iOffset)
{
	int iRdmNum;
	int iX;

	iX = (time_count+iOffset)%10;
	iRdmNum = ((G66RandomNum[iX])%16384) + (time_count%16384);

	return iRdmNum;
}


//###Version2.0
Handle instantMission::SelectTarget (int TargetType)
{
	int iX;
	int iCount;
	Handle hTarget;

	hTarget = NULL;

	if (TargetType==GET_ANY) {
		switch (GetNextRdmNum(0)%3) {
		case 0:	TargetType = GET_BASE;	break;
		case 1:	TargetType = GET_TOWER;	break;
		case 2:	TargetType = GET_EXTR;	break;
		}
	}

	switch (TargetType) {
	case GET_BASE:
		switch (GetNextRdmNum(1)%5) {
		case 0:	hTarget = GetObjectByTeamSlot(strat_team,DLL_TEAM_SLOT_TRAINING);
		case 1:	hTarget = GetObjectByTeamSlot(strat_team,DLL_TEAM_SLOT_ARMORY);
		case 2:	hTarget = GetObjectByTeamSlot(strat_team,DLL_TEAM_SLOT_BOMBERBAY);
		case 3:	hTarget = GetObjectByTeamSlot(strat_team,DLL_TEAM_SLOT_FACTORY);
		case 4:	hTarget = GetObjectByTeamSlot(strat_team,DLL_TEAM_SLOT_RECYCLER);
		}
		break;
	case GET_TOWER:
		iCount = 0;
		for (iX=0; iX<MAX_HT_GUNTWRS; ++iX) {
			if (*(iHTGTptr+iX)==NULL) break;
			else iCount++;
		}
		if (iCount>0) {
			iX = GetNextRdmNum(1)%iCount;
			hTarget = *(iHTGTptr+iX);
		}
		break;
	case GET_EXTR:
		iCount = 0;
		for (iX=0; iX<MAX_HT_EXTRS; ++iX) {
			if (*(iHTExtrptr+iX)==NULL) break;
			else iCount++;
		}
		if (iCount>0) {
			iX = GetNextRdmNum(1)%iCount;
			hTarget = *(iHTExtrptr+iX);
		}
		break;
	}

	if (!IsAround(hTarget)) {
		hTarget = GetObjectByTeamSlot(strat_team,DLL_TEAM_SLOT_FACTORY);
		if (!IsAround(hTarget)) {
			hTarget = GetObjectByTeamSlot(strat_team,DLL_TEAM_SLOT_RECYCLER);
		}
	}
#if defined	LOGFILE
	TIMEPRINT;
	TRACE(" - Target Selected: \n");
	LogOdfName(hTarget);
#endif

	return hTarget;
}


void instantMission::ServiceNearestLeader(int *iServiceptrX)
{
	Handle hNearestLeader1=NULL;
	Handle hNearestLeader2=NULL;
	Handle hNearestLeader3=NULL;
	int iLeaderChoice=0;
	Dist fThisDistance=0.0f;
	Dist fLeastDistance=0.0f;

	int *iLeadptrA;
	int *iServiceptrA = iServiceptrX;
	int *iServiceptrB = iServiceptrA + 1;
	
	for (int iL=0; iL<MAX_LEAD_UNITS; ++iL) {
		iLeadptrA = *(iLeadptr + iL);
		if ((*iLeadptrA!=NULL) 
			&& (!IsOdfTypeFormat(*iLeadptrA,"vtank", GET_CFG))) {	//###Version2.0
			fThisDistance=GetDistance(*iServiceptrA, *iLeadptrA);
			if ((fThisDistance<fLeastDistance) || (fLeastDistance==0.0f)) {
				fLeastDistance=fThisDistance;
				hNearestLeader3=hNearestLeader2;
				hNearestLeader2=hNearestLeader1;
				hNearestLeader1=*iLeadptrA;
			}
		}
	}

	if (hNearestLeader2==NULL) {
		hNearestLeader2=hNearestLeader1;
	}
	if (hNearestLeader3==NULL) {
		hNearestLeader3=hNearestLeader2;
	}

	if (hNearestLeader1==NULL) {
		*iServiceptrB = enemy_recycler;
		Goto(*iServiceptrA,"holdserv");		//###Patch1.3
		//AddToMessagesBox("Servicing Enemy Recycler");
	}
	else {
		iLeaderChoice = GetNextRdmNum(0)%3;
		switch (iLeaderChoice) {
		case 0:
			*iServiceptrB = hNearestLeader3;
			Follow(*iServiceptrA, hNearestLeader3);
			//AddToMessagesBox("Following Nearest Leader3");
			break;
		case 1:
			*iServiceptrB = hNearestLeader2;
			Follow(*iServiceptrA, hNearestLeader2);
			//AddToMessagesBox("Following Nearest Leader2");
			break;
		default:
			*iServiceptrB = hNearestLeader1;
			Follow(*iServiceptrA, hNearestLeader1);
			//AddToMessagesBox("Following Nearest Leader1");
			break;
		}
	}
}


//###Version2.0
void instantMission::AssignSupportUnit(Handle hLeader)
{
	int iX;
	int *iSupportptrX;
	Handle hSupport;

	for (iX=0; iX<MAX_SUPPORT_UNITS; iX++) {
		iSupportptrX = *(iSupportptr+iX);
		if (*iSupportptrX==NULL) {
			break;
		}
		else if (IsAround(*iSupportptrX)) {
			//AddToMessagesBox("Adding Support Unit");
			hSupport = *iSupportptrX;
			*iSupportptrX++;
			if ((*iSupportptrX==NULL) 
				|| (*iSupportptrX==0)) {

				//assign fvfscout66s only to xvsat66x or fvgorg66x
				if (IsOdfFormat(hSupport,"fvfscout66s",GET_NAME)) {
					if ((IsOdfFormat(hLeader,"xvsat66x",GET_NAME)) 
					|| (IsOdfFormat(hLeader,"fvgorg66x",GET_NAME))) {
					#if defined	LOGFILE
						TIMEPRINT;
						TRACE(" - Fury Scout assigned\n");
					#endif
						Defend2(hSupport,hLeader);	
						*iSupportptrX=hLeader;
						break;
					}
				}

				else if (IsOdfTypeFormat(hLeader,"vtank", GET_CFG)) {
					if ((!IsOdfTypeFormat(hSupport,"vwalk", GET_CFG)) 
						&& (!IsOdfFormat(hSupport,"ivrckt", GET_CFG))) {
					#if defined	LOGFILE
						TIMEPRINT;
						TRACE(" - Support unit assigned to tank\n");
					#endif
						Defend2(hSupport,hLeader);
						*iSupportptrX=hLeader;
						break;
					}
				}
				
				else {
				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Support unit assigned\n");
				#endif
					Defend2(hSupport,hLeader);	
					*iSupportptrX=hLeader;
					break;
				}
			}
		}
	}
}


//###Version2.0
void instantMission::AssignServiceUnit(Handle hLeader)
{
	int iX;
	int *iServiceptrX;
	Handle hService;

	for (iX=0; iX<MAX_SERVICE_UNITS; iX++) {
		iServiceptrX = *(iServiceptr+iX);
		if (*iServiceptrX==NULL) {
			break;
		}
		else if (IsAround(*iServiceptrX)) {
			//AddToMessagesBox("Adding Service Unit");
			hService = *iServiceptrX;
			*iServiceptrX++;
			if ((*iServiceptrX==NULL)
				|| (*iServiceptrX==0)) {
			#if defined	LOGFILE
				TIMEPRINT;
				TRACE(" - Service unit assigned\n");
			#endif
				Follow(hService,hLeader);	
				*iServiceptrX = hLeader;
				break;
			}
		}
	}
}


//###Version2.0
void instantMission::DispatchSupportUnits (int TargetType)
{
	int iX;
	int *iSupportptrX;
	Handle hSupport;
	Handle hTarget;

	//dispatch support units
	for (iX=0; iX<MAX_SUPPORT_UNITS; iX++) {
		iSupportptrX = *(iSupportptr+iX);
		if (*iSupportptrX==NULL) {
			break;
		}
		else if (IsAround(*iSupportptrX)) {
			hSupport = *iSupportptrX;
			*iSupportptrX++;
			if ((*iSupportptrX==NULL) 
				|| (*iSupportptrX==0)) {
				hTarget = SelectTarget(TargetType);
				Attack(hSupport, hTarget);
				//AddToMessagesBox("Support Unit Attacking");
			#if defined	LOGFILE
				TIMEPRINT;
				TRACE(" - Dispatching Support Unit \n");
				LogOdfName(hSupport);
			#endif
			}
		}
	}
}


//###Version2.0
void instantMission::DispatchLeaderUnits (int TargetType)
{
	int iX;
	int *iLeadptrX;
	int *iLeadptrY;
	Handle hTarget;

	//dispatch leader units
	for (iX=0; iX<MAX_LEAD_UNITS; ++iX) {
		iLeadptrX = *(iLeadptr+iX);
		iLeadptrY = iLeadptrX + 1;
		if (*iLeadptrX==NULL) {
			break;
		}
		else if (IsAround(*iLeadptrX)) {
			*iLeadptrY=LEADER_ATTACKING;
			hTarget = SelectTarget(TargetType);
			Attack(*iLeadptrX, hTarget);
			//AddToMessagesBox("Leader Unit Attacking");
		#if defined	LOGFILE
			TIMEPRINT;
			TRACE(" - Dispatching Leader Unit \n");
			LogOdfName(*iLeadptrX);
		#endif
		}
	}
}


//###Version2.0
void instantMission::AssembleUnits ()
{
	int iX;
	int *iLeadptrX;
	int *iLeadptrY;
	int *iServiceptrX;
	int *iServiceptrY;
	int *iSupportptrX;
	int *iSupportptrY;

	for (iX=0; iX<MAX_LEAD_UNITS; ++iX) {
		iLeadptrX = *(iLeadptr + iX);
		iLeadptrY = iLeadptrX + 1;
		if (*iLeadptrX==NULL) {
			break;
		}
		else if ((*iLeadptrY==NULL)
			|| (*iLeadptrY==LEADER_IDLE)) {
			if (IsAround(*iLeadptrX)) {
				//leader is holding, ready to move
				*iLeadptrY=LEADER_HOLDING;
				if ((GetNextRdmNum(iX)%2)==0) Goto(*iLeadptrX,"hold1");
				else Goto(*iLeadptrX,"hold2");
			}
		}
	}

	//move service units to assembly point
	for (iX=0; iX<MAX_SERVICE_UNITS; ++iX) {
		iServiceptrX = *(iServiceptr + iX);
		iServiceptrY = iServiceptrX + 1;
		if (*iServiceptrX==NULL) {
			break;
		}
		else if ((*iServiceptrY==NULL)
			|| (*iServiceptrY==0)) {
			if (IsAround(*iServiceptrX)) {
				Goto(*iServiceptrX,"asmbl1");
			}
		}
	}
	
	//move support units to patrol or assembly point
	for (iX=0; iX<MAX_SUPPORT_UNITS; ++iX) {
		iSupportptrX = *(iSupportptr + iX);
		iSupportptrY = iSupportptrX + 1;
		if (*iSupportptrX==NULL) {
			break;
		}
		else if ((*iSupportptrY==NULL)
			|| (*iSupportptrY==0)) {
			if (IsAround(*iSupportptrX)) {
				if ((IsOdfTypeFormat(*iSupportptrX,"vwalk",GET_CFG)) 
					|| (IsOdfFormat(*iSupportptrX,"ivrckt",GET_CFG))) {
					Goto(*iSupportptrX,"asmbl1");
				}
				else {
					if (iMaxPatrol>0) Patrol(*iSupportptrX,"patrol1");
					else {
						if ((GetNextRdmNum(iX)%2)==0) Goto(*iSupportptrX,"hold1");
						else Goto(*iSupportptrX,"hold2");
					}
				}
			}
		}
	}
}


//###Version2.0
void instantMission::AssaultDispatch ()
{
	int iX;
	int iAttackPathChoice;
	Handle hTarget;
	int *iLeadptrX;
	int *iLeadptrY;
	char szTmpPath1[16] = {"\0"};

	for (iX=0; iX<MAX_LEAD_UNITS; ++iX) {
		iLeadptrX = *(iLeadptr+iX);
		iLeadptrY = iLeadptrX + 1;
		if (*iLeadptrX==NULL) {
			break;
		}
		else if (*iLeadptrY==LEADER_HOLDING) {
			if (IsAround(*iLeadptrX)) {
				//leader is attacking
				*iLeadptrY=LEADER_ATTACKING;

				//###Version2.0
				//add service units
				if (have_service) {
					if ((IsOdfFormat(*iLeadptrX,"ivwalk",GET_CFG))
						|| (IsOdfTypeFormat(*iLeadptrX,"vatank",GET_CFG))
						|| (IsOdfFormat(*iLeadptrX,"fvgorg66x",GET_NAME))
						|| (IsOdfFormat(*iLeadptrX,"xvsat66x",GET_NAME))) { 
						AssignServiceUnit(*iLeadptrX);
						if ((G66DifficultyLvl>CFG_LOW) && ((GetNextRdmNum(iX)%3)==0)) {
							AssignServiceUnit(*iLeadptrX);
						}
					}
				}

				//###Version2.0
				//add support units
				AssignSupportUnit(*iLeadptrX);
				if (IsOdfTypeFormat(*iLeadptrX,"vtank",GET_CFG)) {
					if ((G66DifficultyLvl>CFG_LOW) && ((GetNextRdmNum(iX+1)%3)>0)) {
						AssignSupportUnit(*iLeadptrX);
					}
				}
				else if ((IsOdfFormat(*iLeadptrX,"xvsat66x",GET_NAME)) 
					|| (IsOdfFormat(*iLeadptrX,"fvgorg66x",GET_NAME)) 
					|| (IsOdfTypeFormat(*iLeadptrX,"vatank",GET_CFG))) {
					AssignSupportUnit(*iLeadptrX);
				}
				else {
					if ((G66DifficultyLvl>CFG_LOW) && ((GetNextRdmNum(iX+2)%2)>0)) {
						AssignSupportUnit(*iLeadptrX);
					}
				}


				if (IsOdfFormat(*iLeadptrX,"ivwalk",GET_CFG)) {
					hTarget = SelectTarget(GET_BASE);
					Attack(*iLeadptrX,hTarget);
				}
				else {
					if (IsOdfTypeFormat(*iLeadptrX,"vtank",GET_CFG)) {
						if (iMaxMBTAttacks>0) {
							iAttackPathChoice = (GetNextRdmNum(iX+3)%iMaxMBTAttacks)+1;
							sprintf(szTmpPath1, "mbtattack%d", iAttackPathChoice);
						}
						else {
							//check for mbtattack path
							if (bMBTAttack) {
								iAttackPathChoice = 99;
								strcpy(szTmpPath1,"mbtattack");
							}
						}
					}
					else {
						if (iMaxAttacks>0) {
							iAttackPathChoice = (GetNextRdmNum(iX+3)%iMaxAttacks)+1;
							sprintf(szTmpPath1, "attack%d", iAttackPathChoice);
						}
						else {
							//attack any
							iAttackPathChoice = 0;
							hTarget = SelectTarget(GET_ANY);
							Attack(*iLeadptrX,hTarget);
						}
					}

					if (iAttackPathChoice>0) {
						//send the squad to an attack path 
					#if defined	LOGFILE
						TIMEPRINT;
						TRACE1(" - time_count: %d\n", time_count);
						TRACE1(" - Dispatching Squad to Attack Path: %s\n", szTmpPath1);
						LogOdfName(*iLeadptrX);
					#endif
						
						Goto(*iLeadptrX,szTmpPath1);
					}
				}
			}
		}
	}

	//dispatch remaining support units
	DispatchSupportUnits(GET_ANY);
}


//###Version2.0
void instantMission::AssaultBreak ()
{
	int iX;
	Handle hNearestEnemy;
	Handle hTarget;
	int *iLeadptrX;
	int *iSupportptrX;
	int *iSupportptrY;

	////////////////////////////////////////
	// break assault groups at human base
	////////////////////////////////////////
	for (iX=0; iX<MAX_LEAD_UNITS; ++iX) {
		iLeadptrX = *(iLeadptr + iX);
		if (*iLeadptrX==NULL) {
			break;
		}
		if (GetDistance(*iLeadptrX, recycler)<(351+(50*G66DifficultyLvl))) {
			for (iX=0; iX<MAX_SUPPORT_UNITS; iX++) {
				iSupportptrX = *(iSupportptr+iX);
				iSupportptrY = iSupportptrX + 1;
				if (*iSupportptrX==NULL) {
					break;
				}
				if (*iSupportptrY==*iLeadptrX) {
					if (hNearestEnemy=GetNearestEnemy(*iSupportptrY)) 
					{
						Attack(*iSupportptrY, hNearestEnemy);
					}
					else {
						hTarget = SelectTarget(GET_BASE);
						Attack(*iSupportptrY,hTarget);
					}
				}
			}
		}
	}
}


//###Version2.0
void instantMission::DispatchSurprise()
{
	int iX;
	int iRnd;
	int iAttackerMod;
	Handle hAttacker;
	Handle hTarget;
	Handle hSupport;
	Vector vPosition;

	char szBuildODF[16] = {"\0"};
	char szBuildPath[16] = {"\0"};

	char AttackerODF[16];
	memset(AttackerODF,0,sizeof(AttackerODF)); 

	char SupportODF[16];
	memset(SupportODF,0,sizeof(SupportODF)); 

	char PathPoint[16];
	memset(PathPoint,0,sizeof(PathPoint)); 

	switch (GetNextRdmNum(0)%7) {
	case 0:
		if (mySide==SIDE_SCION) strcpy(AttackerODF,"fvwalk");
		else strcpy(AttackerODF,"ivintc");
		iAttackerMod = 3;
		break;
	case 1:
		if (mySide==SIDE_SCION) strcpy(AttackerODF,"fvltank66m");
		else strcpy(AttackerODF,"ivltank66m");
		iAttackerMod = 4;
		break;
	case 2:
		if (mySide==SIDE_SCION) strcpy(AttackerODF,"fvgorg66m");
		else strcpy(AttackerODF,"ivrckt");
		iAttackerMod = 2;
		break;
	case 3:
		if (mySide==SIDE_SCION) strcpy(AttackerODF,"xvsat66");
		else strcpy(AttackerODF,"ivltwalk");
		iAttackerMod = 2;
		break;
	default:
		if (mySide==SIDE_SCION) strcpy(AttackerODF,"fvtank66");
		else strcpy(AttackerODF,"ivtank66");
		iAttackerMod = 3;
		break;
	}

	//###Version2.0
	if (iMaxSurprise > 0) sprintf(PathPoint, "surprise%d",((GetNextRdmNum(1)%iMaxSurprise)+1));
	else strcpy(PathPoint,"build1");

	hTarget = SelectTarget(GET_BASE);

#if defined	LOGFILE
	TIMEPRINT;
	TRACE1(" - Surprise Attack from %s\n", PathPoint);
	TRACE(" - Surprise Attack Target: \n");
	LogOdfName(hTarget);
#endif

	for (iX=0; iX<((GetNextRdmNum(2)%iAttackerMod)+NumHumans); ++iX) {
		if (iX==0) {
			hAttacker=BuildObject(AttackerODF,comp_team,PathPoint);
		}
		else {
			GetPosition(hAttacker, vPosition);
			vPosition=GetPositionNear(vPosition, 5.0f, 10.0f);
			hAttacker=BuildObject(AttackerODF, comp_team, vPosition);
		}
		if (hAttacker) {
			Attack(hAttacker,hTarget);
			if ((iAttackerMod<4) && (GetNextRdmNum(3)%3==0)) {
				if (GetNextRdmNum(4)%2 == 0) {
					if (mySide==SIDE_SCION) strcpy(SupportODF,"fvsent66");
					else strcpy(SupportODF,"ivscout66");
				}
				else {
					if (mySide==SIDE_SCION) strcpy(SupportODF,"fvltank66m");
					else strcpy(SupportODF,"ivltank66m");
				}
				if (hSupport=BuildObject(SupportODF,comp_team,PathPoint)) Defend2(hSupport,hAttacker);
			}
		}
	}

	//Insane swarm
	if (G66DifficultyLvl>CFG_HIGH) {
		memset(szBuildODF,0,sizeof(szBuildODF)); 
		memset(szBuildPath,0,sizeof(szBuildPath)); 
		if (mySide==SIDE_SCION) strcpy(szBuildODF,"fvscout66");
		else strcpy(szBuildODF,"ivmbike");
		if (iMaxSurprise > 0) sprintf(szBuildPath, "surprise%d",((GetNextRdmNum(2)%iMaxSurprise)+1));
		else strcpy(szBuildPath,"build2");
		iRnd = (GetNextRdmNum(3)%3)+3;
		for (iX=0; iX<iRnd; iX++) {
			if (hAttacker=BuildObject(szBuildODF,comp_team,szBuildPath)) Attack(hAttacker,hTarget);
		}
	}

	//Fury Attack
	if (mySide==SIDE_SCION && G66DifficultyLvl>CFG_NORMAL) {
		if ((iGameState == GS_MIDDLE_GAME) || (iGameState == GS_LATE_GAME)
			|| (iGameState == GS_COUP_DEGRAS)) {
			memset(szBuildODF,0,sizeof(szBuildODF)); 
			memset(szBuildPath,0,sizeof(szBuildPath)); 
			strcpy(szBuildODF,"fvsav");
			if (iMaxSurprise > 0) sprintf(szBuildPath, "surprise%d",((GetNextRdmNum(3)%iMaxSurprise)+1));
			else strcpy(szBuildPath,"build2");
			if (hAttacker=BuildObject(szBuildODF,comp_team,szBuildPath)) Attack(hAttacker,hTarget);
			if ((G66DifficultyLvl>CFG_HIGH) && (GetNextRdmNum(NumHumans+1) > 0)) {
				if (iMaxSurprise > 0) sprintf(szBuildPath, "surprise%d",((GetNextRdmNum(4)%iMaxSurprise)+1));
				else strcpy(szBuildPath,"build1");
				if (hAttacker=BuildObject(szBuildODF,comp_team,szBuildPath)) Attack(hAttacker,hTarget);
			}
		}
	}

	iSurpriseInterval = time_count + BASE_SURPRISE_INT + (GetNextRdmNum(2)%SURPRISE_INT_STEP);
}


//###Version2.0
void instantMission::DispatchContradiction()
{
	int iX;
	Handle hAttacker;
	Handle hTarget;
	char szBuildODF[16] = {"\0"};	//###Version2.0
	char szBuildPath[16] = {"\0"};	//###Version2.0
	int *iHumanptrX;

#if defined	LOGFILE
	TIMEPRINT;
	TRACE(" - Contradiction Attack\n");
#endif
	for (iX=0; iX<MAX_HUMAN_UNITS; ++iX) {
		iHumanptrX = *(iHumanptr + iX);
		if (*iHumanptrX==NULL) {
			break;
		}
		if (IsAround(*iHumanptrX)) {
			if ((IsOdfTypeFormat(*iHumanptrX,"vwalk",GET_CFG)) 
				|| (IsOdfTypeFormat(*iHumanptrX,"vatank",GET_CFG))
				|| (IsOdfFormat(*iHumanptrX,"ivrckt",GET_CFG))
				|| (IsOdfTypeFormat(*iHumanptrX,"fvgorg",GET_CFG))) {

				memset(szBuildODF,0,sizeof(szBuildODF)); 
				if (mySide==SIDE_SCION) strcpy(szBuildODF,"fvwalk");
				else strcpy(szBuildODF,"ivtank66");

				if (iMaxSurprise > 0) hAttacker=BuildObject(szBuildODF,comp_team,"surprise1");
				else hAttacker=BuildObject(szBuildODF,comp_team,"build1");
				if (hAttacker) {
					Attack(hAttacker,*iHumanptrX);
					AddSurplusUnit(hAttacker);
				}

				memset(szBuildODF,0,sizeof(szBuildODF)); 
				if (mySide==SIDE_SCION) strcpy(szBuildODF,"fvtank66");
				else strcpy(szBuildODF,"ivltank66m");

				if (iMaxSurprise > 0) hAttacker=BuildObject(szBuildODF,comp_team,"surprise1");
				else hAttacker=BuildObject(szBuildODF,comp_team,"build1");
				if (hAttacker) {
					Attack(hAttacker,*iHumanptrX);
					AddSurplusUnit(hAttacker);
				}

				memset(szBuildODF,0,sizeof(szBuildODF)); 
				if (mySide==SIDE_SCION) strcpy(szBuildODF,"fvltank66m");
				else strcpy(szBuildODF,"ivltank66m");

				if (iMaxSurprise > 0) hAttacker=BuildObject(szBuildODF,comp_team,"surprise1");
				else hAttacker=BuildObject(szBuildODF,comp_team,"build1");
				if (hAttacker) {
					Attack(hAttacker,*iHumanptrX);
					AddSurplusUnit(hAttacker);
				}

				//Fury Attack
				if (mySide==SIDE_SCION && G66DifficultyLvl>CFG_HIGH) {
					memset(szBuildODF,0,sizeof(szBuildODF)); 
					memset(szBuildPath,0,sizeof(szBuildPath)); 
					strcpy(szBuildODF,"fvsav");
					if (iMaxSurprise > 0) sprintf(szBuildPath, "surprise%d",((GetNextRdmNum(2)%iMaxSurprise)+1));
					else strcpy(szBuildPath,"build2");
					if (hAttacker=BuildObject(szBuildODF,comp_team,szBuildPath)) {
						Attack(hAttacker,*iHumanptrX);
						AddSurplusUnit(hAttacker);
					}
				}

				//send only one attack
				break;
			}
		}
	}
		
	//attack the bomber bay
	hTarget = GetObjectByTeamSlot(strat_team,DLL_TEAM_SLOT_BOMBERBAY);
	if ((iGameState == GS_END_GAME) && (IsAround(hTarget))) {
		memset(szBuildODF,0,sizeof(szBuildODF)); 
		if (mySide==SIDE_SCION) strcpy(szBuildODF,"fvtank66");
		else strcpy(szBuildODF,"ivtank66");

		for (iX=0; iX<(G66DifficultyLvl+1); ++iX) {
			if (iMaxSurprise > 0) {
				memset(szBuildPath,0,sizeof(szBuildPath)); 
				sprintf(szBuildPath, "surprise%d",((GetNextRdmNum(2)%iMaxSurprise)+1));
				hAttacker=BuildObject(szBuildODF,comp_team,szBuildPath);
				//hAttacker=BuildObject(szBuildODF,comp_team,"surprise3"));
			}
			else {
				hAttacker=BuildObject(szBuildODF,comp_team,"build2");
			}
			if (hAttacker) {
				Attack(hAttacker,hTarget);
				AddSurplusUnit(hAttacker);
			}
		}
	}

	//reset the attack interval
	iContraInterval = time_count + BASE_CONTRA_INT + (GetNextRdmNum(1)%CONTRA_INT_STEP);
}


//###Version2.0
void instantMission::DispatchService()
{
	int iX;
	int *iServiceptrX;
	int *iServiceptrY;

	for (iX=0; iX<MAX_SERVICE_UNITS; ++iX) {
		iServiceptrX = *(iServiceptr + iX);
		iServiceptrY = iServiceptrX + 1;
		if (*iServiceptrX==NULL) {
			break;
		}
		else if (IsAround(*iServiceptrX)) {
			if ((!IsAround(*iServiceptrY)) 
				|| (*iServiceptrY==enemy_recycler)) {
				*iServiceptrY = 0;
				ServiceNearestLeader(iServiceptrX);
			}
		}
	}
}


//###Version2.0
void instantMission::DispatchSurplus(int TargetType)
{
	int iX;
	Handle hNearestEnemy;
	Handle hTarget;

	for (iX=0; iX<MAX_SURPLUS_UNITS; ++iX) {
		if (*(iSurplusptr+iX)==NULL) {
			break;
		}
		else { 
			if (IsAround(*(iSurplusptr+iX))) {
				if (iGameState==GS_SIEGE) {
					if (hNearestEnemy=GetNearestEnemy(*(iSurplusptr+iX))) 
						Attack(*(iSurplusptr+iX), hNearestEnemy);
					else {
						if (iMaxPatrol>0) Patrol(*(iSurplusptr+iX),"patrol1");
						else {
							hTarget = SelectTarget(TargetType);
							Attack(*(iSurplusptr+iX), hTarget);
						}
					}
				}
				else if (!IsOdfFormat(*(iSurplusptr+iX),"fvartlef",GET_NAME)) {
					hTarget = SelectTarget(TargetType);
					Attack(*(iSurplusptr+iX), hTarget);
				}
			
			#if defined	LOGFILE
				TIMEPRINT;
				TRACE(" - Dispatching Surplus Unit \n");
				LogOdfName(*(iSurplusptr+iX));
			#endif
			}
		}
	}
}


//###Version2.0
void instantMission::DispatchPatrols()
{
	int iX;
	int iAttackPathChoice;
	int *iPatrolptrX;
	int *iPatrolptrY;
	Handle hTarget;
	char szTmpPath1[16] = {"\0"};

	for (iX=0; iX<MAX_PATROL_UNITS; ++iX) 
	{
		iPatrolptrX = *(iPatrolptr + iX);
		iPatrolptrY = iPatrolptrX + 1;
		if (*iPatrolptrX==NULL) 
		{
			break;
		}
		else if (IsAround(*iPatrolptrX)) 
		{
			if (*iPatrolptrY==0) 
			{
				if ((iGameState == GS_SIEGE) 
					|| (iGameState == GS_END_GAME)) 
				{
					if (iMaxPatrol>0) {
						Patrol(*iPatrolptrX,"patrol1");
						//AddToMessagesBox("Sending unit to Patrol1");
						*iPatrolptrY = 1;
					}
					else {
						//attack nearest enemy
						hTarget=GetNearestEnemy(*iPatrolptrX);
						Attack(*iPatrolptrX, hTarget);
						*iPatrolptrY = PATROL_ATTACK;	//set attack status
					}
				}
				else
				{
					if (iMaxPatrol>0) {
						//select a new patrol path
						iAttackPathChoice = (GetNextRdmNum(iX)%iMaxPatrol)+1;

						//set the new patrol path 
					#if defined	LOGFILE
						TIMEPRINT;
						TRACE1(" - Dispatching Unit to Patrol Path: %d\n", iAttackPathChoice);
						LogOdfName(*iPatrolptrX);
					#endif
						sprintf(szTmpPath1, "patrol%d", iAttackPathChoice);
						Patrol(*iPatrolptrX,szTmpPath1);
						*iPatrolptrY = iAttackPathChoice;	//set patrol status
					}
					else {
						//attack extractor
						hTarget = SelectTarget(GET_EXTR);
						Attack(*iPatrolptrX,hTarget);
						*iPatrolptrY = PATROL_ATTACK;	//set attack status
					}
				}
			}
		}
	}
}


//###Version2.0
void instantMission::SwitchPatrols()
{
	int iX;
	int iAttackPathChoice;
	int *iPatrolptrX;
	int *iPatrolptrY;
	Handle hTarget;
	char szTmpPath1[16] = {"\0"};

	//cycle through the patrol unit array
	for (iX=0; iX<MAX_PATROL_UNITS; ++iX) 
	{
		iPatrolptrX = *(iPatrolptr + iX);	//get patrol unit handle
		iPatrolptrY = iPatrolptrX + 1;		//get current status
		if (*iPatrolptrX==NULL) 
		{
			//no more patrol units
			break;
		}
		else if (IsAround(*iPatrolptrX)) 
		{
			//check current status
			if ((*iPatrolptrY!=0) && (*iPatrolptrY!=PATROL_ATTACK)) 
			{
				if (iMaxPatrol>0) {
					//select a new patrol path
					iAttackPathChoice = (GetNextRdmNum(iX)%(iMaxPatrol+2))+1;

					//if same path, cycle to next path
					if (iAttackPathChoice == *iPatrolptrY) 
					{
						iAttackPathChoice++;
						if (iAttackPathChoice > iMaxPatrol) iAttackPathChoice = 1;
					}

					if (iAttackPathChoice > iMaxPatrol) 
					{
						//select an extractor to attack
					#if defined	LOGFILE
						TIMEPRINT;
						TRACE(" - Patrol Unit is Attacking Extractor \n");
						LogOdfName(*iPatrolptrX);
					#endif
						hTarget = SelectTarget(GET_EXTR);
						Attack(*iPatrolptrX,hTarget);
						*iPatrolptrY = PATROL_ATTACK;	//set attack status
					}
					else 
					{
						//set the new patrol path 
					#if defined	LOGFILE
						TIMEPRINT;
						TRACE1(" - Switching Unit to Patrol Path: %d\n", iAttackPathChoice);
						LogOdfName(*iPatrolptrX);
					#endif
						sprintf(szTmpPath1, "patrol%d", iAttackPathChoice);
						Patrol(*iPatrolptrX,szTmpPath1);
						*iPatrolptrY = iAttackPathChoice;	//set patrol status
					}
				}
				else {
					//attack something
					hTarget = SelectTarget(GET_ANY);
					Attack(*iPatrolptrX,hTarget);
					*iPatrolptrY = PATROL_ATTACK;	//set attack status
				}
			}
		}
	}
}


//###Version2.0
void instantMission::CheckSubversion()
{
	///////////////////////////////////
	// Check for subversion by Scion
	///////////////////////////////////

	bool bFoundIt;
	bool bSkipIt;
	int iX;
	int iS;
	int *iHumanptrX;
	int *iHumanptrZ;
	Handle hSubverted;
	Handle hNearestEnemy;
	Handle hTarget;

	bFoundIt=false;
	for (iX=0; iX<MAX_HUMAN_UNITS; ++iX) {
		iHumanptrX = *(iHumanptr+iX);
		if (*iHumanptrX==NULL) {
			if (bFoundIt) {
				iHumanptrX = *(iHumanptr+(iX-1));
				*iHumanptrZ++ = *iHumanptrX;
				*iHumanptrX++ = NULL;  //unit id
				*iHumanptrZ++ = *iHumanptrX;
				*iHumanptrX++ = 0;  //number kills
				*iHumanptrZ = *iHumanptrX;
				*iHumanptrX = 0;    //skill level
			}
			break;
		}
		else if ((GetWhoShotMe(*iHumanptrX))==hSubverter) {
			if (IsPlayer(*iHumanptrX)) {
				break;
			}
			else {
				hSubverted=*iHumanptrX;
				iHumanptrZ=iHumanptrX;
				*iHumanptrX++=NULL;	//unit id
				*iHumanptrX++=0;	//number kills
				*iHumanptrX=0;		//skill level
				bFoundIt=true;
			}
		}
	}

	if (bFoundIt) {
		bSkipIt = false;
		if ((IsOdfFormat(hSubverted,"ibgtow",GET_CFG))
			|| (IsOdfFormat(hSubverted,"ibgtow66m",GET_CFG))
			|| (IsOdfFormat(hSubverted,"ibrtow266m",GET_CFG))
			|| (IsOdfFormat(hSubverted,"fbspir",GET_CFG))
			|| (IsOdfFormat(hSubverted,"fbspir66m",GET_CFG))
			|| (IsOdfFormat(hSubverted,"fbRspir66m",GET_CFG))) {
			if ((GetNextRdmNum(0)%3)>0) {	//was 4, build 19
				bSkipIt = true;
			}
		}

		//if ((GetCurHealth(hSubvert))>((GetMaxHealth(hSubvert))/2)) {
		//	bSkipIt = true;
		//}

		if (!bSkipIt) {
			SetTeamNum(hSubverted,comp_team);
			//AddHealth(hSubverted, 1500);
			//AddAmmo(hSubverted, 1000);
			SetCurHealth(hSubverted, (GetMaxHealth(hSubverted)));
			SetCurAmmo(hSubverted, (GetMaxAmmo(hSubverted)));

			//give the subverted a new weapon
			if ((IsOdfTypeFormat(hSubverted,"vturr",GET_CFG))
			|| (IsOdfFormat(hSubverted,"ivscout",GET_CFG))
			|| (IsOdfFormat(hSubverted,"fvltank66m",GET_CFG))) {
				switch (GetNextRdmNum(1)%3) {
				case 1:		GiveWeapon(hSubverted,"gfluxgn66c"); break;
				case 2:		GiveWeapon(hSubverted,"gqteps66c"); break;
				default:	GiveWeapon(hSubverted,"gzapgn66c"); break;
				}
			}
			if ((IsOdfTypeFormat(hSubverted,"vtank",GET_CFG))
			|| (IsOdfTypeFormat(hSubverted,"vatank",GET_CFG))
			|| (IsOdfFormat(hSubverted,"fvscout",GET_CFG))
			|| (IsOdfFormat(hSubverted,"ivltank",GET_CFG))) {
				switch (GetNextRdmNum(1)%3) {
				case 1:		GiveWeapon(hSubverted,"gactnc_c"); break;
				case 2:		GiveWeapon(hSubverted,"gshower_c"); break;
				default:	GiveWeapon(hSubverted,"gomburst2_c"); break;
				}
			}
			if ((IsOdfFormat(hSubverted,"ivmisl",GET_CFG))
			|| (IsOdfFormat(hSubverted,"ivrckt",GET_CFG))
			|| (IsOdfFormat(hSubverted,"fvarch",GET_CFG))) {
				switch (GetNextRdmNum(1)%2) {
				case 1:		GiveWeapon(hSubverted,"gheatrkt_c"); break;
				default:	GiveWeapon(hSubverted,"gkrknmsl_c"); break;
				}
			}

			//add to support list
			if ((!IsOdfFormat(hSubverted,"ibgtow",GET_CFG))
			&& (!IsOdfFormat(hSubverted,"ibgtow66m",GET_CFG))
			&& (!IsOdfFormat(hSubverted,"ibrtow266m",GET_CFG))
			&& (!IsOdfFormat(hSubverted,"fbspir",GET_CFG))
			&& (!IsOdfFormat(hSubverted,"fbspir66m",GET_CFG))
			&& (!IsOdfFormat(hSubverted,"fbRspir66m",GET_CFG))
			&& (!IsOdfTypeFormat(hSubverted,"vturr",GET_CFG))) {
				for (iS=0; iS<MAX_SURPLUS_UNITS; ++iS) {
					if (*(iSurplusptr+iS)==NULL) {
						*(iSurplusptr+iS)=hSubverted;
						break;
					}
				}
				if (hNearestEnemy=GetNearestEnemy(hSubverted)) {
					Attack(hSubverted,hNearestEnemy);
				}
				else {
					hTarget = SelectTarget(GET_ANY);
					Attack(hSubverted,hTarget);
				}
			}
		}
	}
}


//###Version2.0
void instantMission::ArrayCleanup() 
{
	bool bFoundIt;
	int iN;
	int iX;
	int *iLeadptrX;
	int *iLeadptrZ;
	int *iServiceptrX;
	int *iServiceptrZ;
	int *iSupportptrX;
	int *iSupportptrZ;
	int *iHumanptrX;
	int *iHumanptrZ;

	//cleanup Surplus Unit array
	for (iX=0; iX<MAX_SURPLUS_UNITS; ++iX) {
		if (*(iSurplusptr+iX)!=NULL) {
			if (!IsAround(*(iSurplusptr+iX))) *(iSurplusptr+iX) = NULL;
		}
		if (*(iSurplusptr+iX)==NULL) {
			bFoundIt = false;
			for (iN=iX; iN<MAX_SURPLUS_UNITS; ++iN) {
				if (*(iSurplusptr+iN)!=NULL) {
					if (!IsAround(*(iSurplusptr+iN))) *(iSurplusptr+iN) = NULL;
					else {
						*(iSurplusptr+iX) = *(iSurplusptr+iN);
						*(iSurplusptr+iN) = NULL;
						bFoundIt=true;
						break;
					}
				}
			}
			if (!bFoundIt) break;
		}
	}

	//cleanup Gun Tower array
	for (iX=0; iX<MAX_HT_GUNTWRS; ++iX) {
		if (*(iHTGTptr+iX)!=NULL) {
			if (!IsAround(*(iHTGTptr+iX))) *(iHTGTptr+iX) = NULL;
		}
		if (*(iHTGTptr+iX)==NULL) {
			bFoundIt = false;
			for (iN=iX; iN<MAX_HT_GUNTWRS; ++iN) {
				if (*(iHTGTptr+iN)!=NULL) {
					if (!IsAround(*(iHTGTptr+iX))) *(iHTGTptr+iX) = NULL;
					else {
						*(iHTGTptr+iX) = *(iHTGTptr+iN);
						*(iHTGTptr+iN) = NULL;
						bFoundIt = true;
						break;
					}
				}
			}
			if (!bFoundIt) break;
		}
	}

	//cleanup Extractor array
	for (iX=0; iX<MAX_HT_EXTRS; ++iX) {
		if (*(iHTExtrptr+iX)!=NULL) {
			if (!IsAround(*(iHTExtrptr+iX))) *(iHTExtrptr+iX) = NULL;
		}
		if (*(iHTExtrptr+iX)==NULL) {
			bFoundIt = false;
			for (iN=iX; iN<MAX_HT_EXTRS; ++iN) {
				if (*(iHTExtrptr+iN)!=NULL) {
					if (!IsAround(*(iHTExtrptr+iX))) *(iHTExtrptr+iX) = NULL;
					else {
						*(iHTExtrptr+iX) = *(iHTExtrptr+iN);
						*(iHTExtrptr+iN) = NULL;
						bFoundIt=true;
						break;
					}
				}
			}
			if (!bFoundIt) break;
		}
	}

	//cleanup Service Unit array
	for (iX=0; iX<MAX_SERVICE_UNITS; ++iX) {
		iServiceptrX = *(iServiceptr+iX);
		if (*iServiceptrX!=NULL) {
			if (!IsAround(*iServiceptrX)) *iServiceptrX = NULL;
		}
		if (*iServiceptrX==NULL) {
			bFoundIt = false;
			for (iN=iX; iN<MAX_SERVICE_UNITS; ++iN) {
				iServiceptrZ = *(iServiceptr+iN);
				if (*iServiceptrZ!=NULL) {
					if (!IsAround(*iServiceptrX)) *iServiceptrX = NULL;
					else {
						*iServiceptrX++ = *iServiceptrZ;
						*iServiceptrZ++ = NULL;
						*iServiceptrX = *iServiceptrZ;
						*iServiceptrZ = NULL;
						bFoundIt=true;
						break;
					}
				}
			}
			if (!bFoundIt) break;
		}
	}

	//cleanup Support Unit array
	for (iX=0; iX<MAX_SUPPORT_UNITS; ++iX) {
		iSupportptrX = *(iSupportptr+iX);
		if (*iSupportptrX!=NULL) {
			if (!IsAround(*iSupportptrX)) *iSupportptrX = NULL;
		}
		if (*iSupportptrX==NULL) {
			bFoundIt = false;
			for (iN=iX; iN<MAX_SUPPORT_UNITS; ++iN) {
				iSupportptrZ = *(iSupportptr+iN);
				if (*iSupportptrZ!=NULL) {
					if (!IsAround(*iSupportptrX)) *iSupportptrX = NULL;
					else {
						*iSupportptrX++ = *iSupportptrZ;
						*iSupportptrZ++ = NULL;
						*iSupportptrX = *iSupportptrZ;
						*iSupportptrZ = NULL;
						bFoundIt=true;
						break;
					}
				}
			}
			if (!bFoundIt) break;
		}
	}

	//cleanup Leader Unit array
	for (iX=0; iX<MAX_LEAD_UNITS; ++iX) {
		iLeadptrX = *(iLeadptr+iX);
		if (*iLeadptrX!=NULL) {
			if (!IsAround(*iLeadptrX)) *iLeadptrX = NULL;
		}
		if (*iLeadptrX==NULL) {
			bFoundIt = false;
			for (iN=iX; iN<MAX_LEAD_UNITS; ++iN) {
				iLeadptrZ = *(iLeadptr+iN);
				if (*iLeadptrZ!=NULL) {
					if (!IsAround(*iLeadptrX)) *iLeadptrX = NULL;
					else {
						*iLeadptrX++ = *iLeadptrZ;
						*iLeadptrZ++ = NULL;
						*iLeadptrX = *iLeadptrZ;
						*iLeadptrZ = NULL;
						bFoundIt=true;
						break;
					}
				}
			}
			if (!bFoundIt) break;
		}
	}

	//cleanup Human Unit array
	for (iX=0; iX<MAX_HUMAN_UNITS; ++iX) {
		iHumanptrX = *(iHumanptr+iX);
		if (*iHumanptrX!=NULL) {
			if (!IsAround(*iHumanptrX)) *iHumanptrX = NULL;
		}
		if (*iHumanptrX==NULL) {
			bFoundIt = false;
			for (iN=iX; iN<MAX_HUMAN_UNITS; ++iN) {
				iHumanptrZ = *(iHumanptr+iN);
				if (*iHumanptrZ!=NULL) {
					if (!IsAround(*iHumanptrX)) *iHumanptrX = NULL;
					else {
						*iHumanptrX++ = *iHumanptrZ;
						*iHumanptrZ++ = NULL;
						*iHumanptrX++ = *iHumanptrZ;
						*iHumanptrZ++ = NULL;
						*iHumanptrX = *iHumanptrZ;
						*iHumanptrZ = NULL;
						bFoundIt=true;
						break;
					}
				}
			}
			if (!bFoundIt) break;
		}
	}
}


//###Version2.0
void instantMission::SelectEarlyAIP (int iEarlyAIP)
{
	int stratchoice;
	//int stratchoice = turn_counter%2;

	if (iEarlyAIP!=0)
		stratchoice = iEarlyAIP-1;
	else
		stratchoice = GetNextRdmNum(0)%4;

	switch (stratchoice) {
	case 1:
		SetCPUAIPlan(mySide,HumanSide,AIPType2);
		//AddToMessagesBox("AIP 2 Selected");
		break;
	case 2:
		SetCPUAIPlan(mySide,HumanSide,AIPType3);
		//AddToMessagesBox("AIP 3 Selected");
		break;
	case 3:
		SetCPUAIPlan(mySide,HumanSide,AIPType4);
		//AddToMessagesBox("AIP 4 Selected");
		break;
	default:
		SetCPUAIPlan(mySide,HumanSide,AIPType1);
		//AddToMessagesBox("AIP 1 Selected");
		break;
	}

#if defined	LOGFILE
	TIMEPRINT;
	TRACE1(" - AIP Plan: %d\n", stratchoice+1);
#endif

	//save early game selection
	G66EarlyAIP = stratchoice;
}


//###Version2.0
void instantMission::SprinkleScrap(char *PoolPoint, int iModulus, int iBaseCnt)
{
	int iX;
	int iRndCnt;
	Handle hX;
	Vector vPosition;
	
	hX=BuildObject("npscrx",0,PoolPoint);
	if (hX) {
		iRndCnt = (GetNextRdmNum(0)%iModulus) + iBaseCnt;
		for (iX=0;iX<iRndCnt;iX++) {
			GetPosition(hX, vPosition);
			vPosition = GetPositionNear(vPosition, 4.0f, 24.0f);
			BuildObject("npscrx",0,vPosition);
		}
	}
}


//###Version2.0
void instantMission::SprinkleScrap2(char *PoolPoint, int iScrapCnt)
{
	int iX;
	Handle hX;
	Vector vPosition;
	
	hX=BuildObject("npscrx",0,PoolPoint);
	if (hX) {
		for (iX=0;iX<iScrapCnt;iX++) {
			GetPosition(hX, vPosition);
			vPosition = GetPositionNear(vPosition, 4.0f, 24.0f);
			BuildObject("npscrx",0,vPosition);
		}
	}
}


//###Version2.0
void instantMission::ScatterMines(char *MinePoint, int iModulus, int iBaseCnt)
{
	int iX;
	int iRndCnt;
	Handle hX;
	Vector vPosition;
	
	if (mySide==1) hX=BuildObject("zapmn66m",comp_team,MinePoint);
	else hX=BuildObject("proxmn66m",comp_team,MinePoint);
	if (hX) {
		iRndCnt=(int(GetRandomFloat(32768))%iModulus)+iBaseCnt;
		for (iX=0;iX<iRndCnt;iX++) {
			GetPosition(hX, vPosition);
			vPosition=GetPositionNear(vPosition, 30.0f, 60.0f);
			if (mySide==1) BuildObject("zapmn66m",comp_team,vPosition);
			else BuildObject("proxmn66m",comp_team,vPosition);
		}
	}
}


//###Version2.0
void instantMission::ScatterJaks(char *HerdPoint, int iModulus, int iBaseCnt)
{
	int iX;
	int iRndCnt;
	Handle hX;
	Vector vPosition;
	
	hX=BuildObject("mcjak01",0,HerdPoint);
	if (hX) {
		iRndCnt = (GetNextRdmNum(0)%iModulus) + iBaseCnt;
		for (iX=0;iX<iRndCnt;iX++) {
			GetPosition(hX, vPosition);
			vPosition = GetPositionNear(vPosition, 4.0f, 24.0f);
			BuildObject("mcjak01",0,vPosition);
		}
	}
}


//###Version2.0
void instantMission::ScatterRhinos(char *HerdPoint, int iModulus, int iBaseCnt)
{
	int iX;
	int iRndCnt;
	Handle hX;
	Vector vPosition;
	
	hX=BuildObject("bcrhino",0,HerdPoint);
	if (hX) {
		iRndCnt = (GetNextRdmNum(0)%iModulus) + iBaseCnt;
		for (iX=0;iX<iRndCnt;iX++) {
			GetPosition(hX, vPosition);
			vPosition = GetPositionNear(vPosition, 4.0f, 24.0f);
			BuildObject("bcrhino",0,vPosition);
		}
	}
}


//###Version2.0
void instantMission::DoEarthquakes()
{
	int iX;
	int iCnt;
	Handle hTarget;
	char szTmpPath1[16] = {"\0"};
	float fEQMagnitude=0.0f;

	//damage key units, human team
	long dwDmg = long(GetNextRdmNum(0)%5)*10;
	if ((iEQStatus==1) || (iEQStatus==2)) {
		hTarget = GetObjectByTeamSlot(strat_team,DLL_TEAM_SLOT_RECYCLER);
		if (IsAround(hTarget)) Damage(hTarget,dwDmg);
		hTarget = GetObjectByTeamSlot(strat_team,DLL_TEAM_SLOT_FACTORY);
		if (IsAround(hTarget)) Damage(hTarget,dwDmg);
		hTarget = GetObjectByTeamSlot(strat_team,DLL_TEAM_SLOT_ARMORY);
		if (IsAround(hTarget)) Damage(hTarget,dwDmg);
		hTarget = GetObjectByTeamSlot(strat_team,DLL_TEAM_SLOT_TRAINING);
		if (IsAround(hTarget)) Damage(hTarget,dwDmg);
		hTarget = GetObjectByTeamSlot(strat_team,DLL_TEAM_SLOT_BOMBERBAY);
		if (IsAround(hTarget)) Damage(hTarget,dwDmg);
		if (IsAround(hTechCtr)) Damage(hTechCtr,dwDmg);

		//damage extractors
		for (iX=0; iX<MAX_HT_EXTRS; ++iX) {
			if (*(iHTExtrptr+iX)==NULL) {
				break;
			}
			if (IsAround(*(iHTExtrptr+iX))) Damage(*(iHTExtrptr+iX),dwDmg);
		}

		//damage gun towers
		for (iX=0; iX<MAX_HT_GUNTWRS; ++iX) {
			if (*(iHTGTptr+iX)==NULL) {
				break;
			}
			if (IsAround(*(iHTGTptr+iX))) Damage(*(iHTGTptr+iX),dwDmg);
		}
	}

	//start, update, and stop earthquakes
	if (time_count%iEQInterval==0) {
		switch (iEQStatus) {
		default: //start earthquake
			fEQMagnitude = float(((GetNextRdmNum(0)%5)+1) * 3);
			StartEarthQuake(fEQMagnitude);

			if (G66Geysers==CFG_ON) {
				//start geysers
				memset(szTmpPath1,0,sizeof(szTmpPath1));
				for (iCnt=1;iCnt<=MAX_GEYSERS;iCnt++) {
					sprintf(szTmpPath1, "geyser%d",iCnt);
					switch (int(GetNextRdmNum(1)%(2+iCnt))) {
					default:	BuildObject("geyser662a",0,szTmpPath1);	break;
					case 1:		BuildObject("geyser662b",0,szTmpPath1); break;
					case 2:		BuildObject("geyser662c",0,szTmpPath1);	break;
					case 4:		BuildObject("geyser662b",0,szTmpPath1); break;
					case 5:		BuildObject("geyser662c",0,szTmpPath1);	break;
					case 7:		BuildObject("geyser662b",0,szTmpPath1); break;
					case 8:		BuildObject("geyser662c",0,szTmpPath1);	break;
					case 10:	BuildObject("geyser662b",0,szTmpPath1); break;
					}
				}

				//start volcanoes
				memset(szTmpPath1,0,sizeof(szTmpPath1));
				for (iCnt=1;iCnt<=MAX_GEYSERS;iCnt++) {
					sprintf(szTmpPath1, "volcano%d",iCnt);
					switch (int(GetNextRdmNum(1)%(2+iCnt))) {
					default:	BuildObject("volcno662a",0,szTmpPath1);	break;
					case 1:		BuildObject("volcno662b",0,szTmpPath1); break;
					case 2:		BuildObject("volcno662c",0,szTmpPath1);	break;
					case 4:		BuildObject("volcno662b",0,szTmpPath1); break;
					case 5:		BuildObject("volcno662c",0,szTmpPath1);	break;
					case 7:		BuildObject("volcno662b",0,szTmpPath1); break;
					case 8:		BuildObject("volcno662c",0,szTmpPath1);	break;
					case 10:	BuildObject("volcno662b",0,szTmpPath1); break;
					}
				}

				//start smokers
				memset(szTmpPath1,0,sizeof(szTmpPath1));
				for (iCnt=1;iCnt<=MAX_GEYSERS;iCnt++) {
					sprintf(szTmpPath1, "smoker%d",iCnt);
					switch (int(GetNextRdmNum(1)%(2+iCnt))) {
					default:	BuildObject("smoker662a",0,szTmpPath1);	break;
					case 1:		BuildObject("smoker662b",0,szTmpPath1); break;
					case 2:		BuildObject("smoker662c",0,szTmpPath1);	break;
					case 4:		BuildObject("smoker662b",0,szTmpPath1); break;
					case 5:		BuildObject("smoker662c",0,szTmpPath1);	break;
					case 7:		BuildObject("smoker662b",0,szTmpPath1); break;
					case 8:		BuildObject("smoker662c",0,szTmpPath1);	break;
					case 10:	BuildObject("smoker662b",0,szTmpPath1); break;
					}
				}

				//start lava boilers
				//@@@disabled until clanking sound remedied
				/*
				memset(szTmpPath1,0,sizeof(szTmpPath1));
				for (iCnt=1;iCnt<=MAX_GEYSERS;iCnt++) {
					sprintf(szTmpPath1, "lavabl%d",iCnt);
					switch (int(GetNextRdmNum(1)%(2+iCnt))) {
					default:	BuildObject("lavabl662a",0,szTmpPath1);	break;
					case 1:		BuildObject("lavabl662b",0,szTmpPath1); break;
					case 2:		BuildObject("lavabl662a",0,szTmpPath1);	break;
					case 4:		BuildObject("lavabl662b",0,szTmpPath1); break;
					case 5:		BuildObject("lavabl662a",0,szTmpPath1);	break;
					case 7:		BuildObject("lavabl662b",0,szTmpPath1); break;
					case 8:		BuildObject("lavabl662a",0,szTmpPath1);	break;
					case 10:	BuildObject("lavabl662b",0,szTmpPath1); break;
					}
				}
				*/
			}

			iEQInterval = time_count + (32 + (GetNextRdmNum(2)%7)*8);
			iEQStatus=1;
			break;
		case 1: //update earthquake
			fEQMagnitude = fEQMagnitude + ((GetNextRdmNum(3)%5) * 3);
			UpdateEarthQuake(fEQMagnitude);
			iEQInterval = time_count + (12 + (GetNextRdmNum(4)%5)*8);
			iEQStatus=2;
			break;
		case 2: //update earthquake
			fEQMagnitude = fEQMagnitude - ((GetNextRdmNum(3)%4) * 3);
			UpdateEarthQuake(fEQMagnitude);
			iEQInterval = time_count + (12 + ((GetNextRdmNum(4)%3)+1)*8);
			iEQStatus=3;
			break;
		case 3: //stop earthquake
			StopEarthQuake();
			iEQInterval = time_count + ((((GetNextRdmNum(3)%5)*4) + 8)*600 + (GetNextRdmNum(4)%30)*8);
			iEQStatus=0;
			break;
		}
	}
}


//###Version2.0
void instantMission::CrateDrops()
{
	Handle hX;
	Vector vPosition;

	switch (iCrateDrop) {
	case 1:
		if (hX=BuildObject("ibcrat01", 0, "power1")) {
			GetPosition(hX, vPosition);
			if (hPNav=BuildObject("ibnav", strat_team, vPosition))
			{
				SetObjectiveName(hPNav,"Weapon Drop");
				SetObjectiveOn(hPNav);
			}
			vPosition = GetPositionNear(vPosition, 5.0f, 10.0f);
			if (HumanSide==SIDE_ISDF) {
				switch (GetNextRdmNum(0)%4) {
				default:	BuildObject("apifluxgn66", 0, vPosition);	break;
				case 2:		BuildObject("apihellbr66", 0, vPosition);	break;
				case 3:		BuildObject("apfqteps66", 0, vPosition);	break;
				}
			}
			else {
				switch (GetNextRdmNum(0)%4) {
				default:	BuildObject("apfqteps66", 0, vPosition);	break;
				case 2:		BuildObject("apilaser66", 0, vPosition);	break;
				case 3:		BuildObject("apifluxgn66", 0, vPosition);	break;
				}
			}
		}
		iCrateDrop++;
		break;
	case 2:
		if (hX=BuildObject("ibcrat01", 0, "power2")) {
			GetPosition(hX, vPosition);
			if (IsAround(hPNav)) RemoveObject(hPNav);
			if (hPNav=BuildObject("ibnav", strat_team, vPosition))
			{
				SetObjectiveName(hPNav,"Weapon Drop");
				SetObjectiveOn(hPNav);
			}
			vPosition = GetPositionNear(vPosition, 5.0f, 10.0f);
			if (HumanSide==SIDE_ISDF) {
				switch (GetNextRdmNum(0)%4) {
				default:	BuildObject("apharpn", 0, vPosition);	break;
				case 2:		BuildObject("apfgaussg66", 0, vPosition);	break;
				case 3:		BuildObject("apactnc", 0, vPosition);	break;
				}
			}
			else {
				switch (GetNextRdmNum(0)%4) {
				default:	BuildObject("apxnstr", 0, vPosition);	break;
				case 2:		BuildObject("apshower", 0, vPosition);	break;
				case 3:		BuildObject("aphtrkt", 0, vPosition);	break;
				}
			}
		}
		iCrateDrop++;
		break;
	case 3:
		if (hX=BuildObject("ibcrat01", 0, "power3")) {
			GetPosition(hX, vPosition);
			if (IsAround(hPNav)) RemoveObject(hPNav);
			if (hPNav=BuildObject("ibnav", strat_team, vPosition))
			{
				SetObjectiveName(hPNav,"Weapon Drop");
				SetObjectiveOn(hPNav);
			}
			vPosition = GetPositionNear(vPosition, 5.0f, 10.0f);
			if (HumanSide==SIDE_ISDF) {
				switch (GetNextRdmNum(0)%4) {
				default:	BuildObject("aprailg", 0, vPosition);	break;
				case 2:		BuildObject("aphtrkt", 0, vPosition);	break;
				case 3:		BuildObject("apombst2", 0, vPosition);	break;
				}
			}
			else {
				switch (GetNextRdmNum(0)%4) {
				default:	BuildObject("apkrknmsl", 0, vPosition);	break;
				case 2:		BuildObject("aphtrkt", 0, vPosition);	break;
				case 3:		BuildObject("aphlngn", 0, vPosition);	break;
				}
			}
			vPosition = GetPositionNear(vPosition, 5.0f, 10.0f);
			BuildObject("apammo", 0, vPosition);
		}
		iCrateDrop++;
		break;
	case 4:
		if (hX=BuildObject("ibcrat01", 0, "power4")) {
			GetPosition(hX, vPosition);
			if (IsAround(hPNav)) RemoveObject(hPNav);
			if (hPNav=BuildObject("ibnav", strat_team, vPosition))
			{
				SetObjectiveName(hPNav,"Weapon Drop");
				SetObjectiveOn(hPNav);
			}
			vPosition = GetPositionNear(vPosition, 5.0f, 10.0f);
			if (HumanSide==SIDE_ISDF) {
				switch (GetNextRdmNum(0)%4) {
				default:	BuildObject("apshower", 0, vPosition);	break;
				case 2:		BuildObject("apxnstr", 0, vPosition);	break;
				case 3:		BuildObject("apombst2", 0, vPosition);	break;
				}
			}
			else {
				switch (GetNextRdmNum(0)%4) {
				default:	BuildObject("aphlngn", 0, vPosition);	break;
				case 2:		BuildObject("aprailg", 0, vPosition);	break;
				case 3:		BuildObject("aphtrkt", 0, vPosition);	break;
				}
			}
			vPosition = GetPositionNear(vPosition, 5.0f, 10.0f);
			BuildObject("apammo", 0, vPosition);
			vPosition = GetPositionNear(vPosition, 5.0f, 10.0f);
			BuildObject("aprepa", 0, vPosition);
		}
		iCrateDrop++;
		break;
	default:
		iCrateDrop = 0;
		G66HTCrateDrops = CFG_OFF;
		break;
	}
}


void instantMission::RespawnCPUVehicles(void)
{
	bool bBuildIt;
	int iRespawnInt;
	int build_team;
	int pathCount;
	Handle h1;
	Handle h2;
	Handle hX;
	char **pathNames;
	GetAiPaths(pathCount, pathNames);
	size_t len;

	for (int i = 0; i < pathCount; ++i) {
		bBuildIt=false;
		iRespawnInt=0;

		char *Label = pathNames[i];
		if(strncmp(Label,"rsp",3)==0) {
			// Starts with RSP. Process it.

			const int MaxODFLen=32;
			char respawnInt[MaxODFLen];
			char ODFName1[MaxODFLen];
			char ODFName2[MaxODFLen];
			char BuildODF[MaxODFLen];
			
			// Prezap full string contents so we don't have to null-term later
			memset(respawnInt,0,sizeof(respawnInt));
			memset(ODFName1,0,sizeof(ODFName1));
			memset(ODFName2,0,sizeof(ODFName2));
			memset(BuildODF,0,sizeof(BuildODF));
			
			char *pUnderscore = strchr(Label,'_');
			if(pUnderscore == NULL)
				continue; // Misformat! No _ found! Bail!

			char *pUnderscore2 = strchr(pUnderscore+1,'_');
			if(pUnderscore2 == NULL) {
				// Only 1 underscore in the name, e.g. (rspX#_nnn).
				continue; // Misformat! Only 1 _ found! Bail!
			}

			char *pUnderscore3 = strchr(pUnderscore2+1,'_');
			if(pUnderscore3 == NULL) {
				// 2 underscores in the name, e.g. (rspX#_nnn_ivturr).
				size_t len = (pUnderscore2 - pUnderscore) - 1;
				if(len > (sizeof(respawnInt) - 1))
					len = (sizeof(respawnInt) - 1);
				strncpy(respawnInt,pUnderscore+1,len);

				strncpy(ODFName1,pUnderscore2+1,sizeof(ODFName1) - 1);
			}
			else {
				// 3 underscores in the name, e.g. (rspX#_nnn_ivturr_fvturr). 
				size_t len = (pUnderscore2 - pUnderscore) - 1;
				if(len > (sizeof(respawnInt) - 1))
					len = (sizeof(respawnInt) - 1);
				strncpy(respawnInt,pUnderscore+1,len);

				len = (pUnderscore3 - pUnderscore2) - 1;
				if(len > (sizeof(ODFName1) - 1))
					len = (sizeof(ODFName1) - 1);
				strncpy(ODFName1,pUnderscore2+1,len);

				strncpy(ODFName2,pUnderscore3+1,sizeof(ODFName2) - 1);
			}

			len = strlen(respawnInt);
			if((len > 0) && (respawnInt[len-1] == '_'))
				respawnInt[len-1] = '\0';

			len = strlen(ODFName1);
			if((len > 0) && (ODFName1[len-1] == '_'))
				ODFName1[len-1] = '\0';

			len = strlen(ODFName2);
			if((len > 0) && (ODFName2[len-1] == '_'))
				ODFName2[len-1] = '\0';

			// convert respawn interval string to integer
			iRespawnInt = atoi(respawnInt);

			// respawn interval must be non-zero
			if (iRespawnInt==0)
				continue; // Misformat! respawn 0! Bail!

			// respawn interval?
			if (time_count%(iRespawnInt*10)==0) {
				// set marker to check for same unit nearby
				h1=BuildObject("npscrx",0,Label);
				
				// preset build ODF
				strcpy(BuildODF,ODFName2);

				// build a unit for the computer team
				if ((strncmp(Label,"rspc",4)==0) || (strncmp(Label,"rspC",4)==0)) {
					if ((!ODFName2[0]) || (mySide==SIDE_ISDF)) strcpy(BuildODF,ODFName1);
					h2=GetNearestVehicle(h1);
					build_team = comp_team;
				}
				// build a unit for the human team
				else if ((strncmp(Label,"rsph",4)==0) || (strncmp(Label,"rspH",4)==0)) {
					if ((!ODFName2[0]) || (HumanSide==SIDE_ISDF)) strcpy(BuildODF,ODFName1);
					h2=GetNearestVehicle(h1);
					build_team = strat_team;
				}
				// build a neutral unit, empty if a vehicle
				else {
					if ((!ODFName2[0]) || (HumanSide==SIDE_ISDF)) strcpy(BuildODF,ODFName1);
					h2=GetNearestObject(h1);
					build_team = 0;
				}

				if (!IsOdf(h2,BuildODF)) bBuildIt=true;
				if (!bBuildIt) {
					if (GetDistance(h1,h2)>80) bBuildIt=true;
				}

				// build the unit
				if (bBuildIt) {
					if (build_team==0) {
						if (strnicmp(BuildODF+1,"v",1)==0) {
							//build neutral vehicles without pilot
							//AddToMessagesBox("Building empty vehicle.");
							//hX=BuildEmptyCraftNear(h1, BuildODF, 0, 0.0f, 0.0f);
							hX=BuildObject(BuildODF,0,Label);
							KillPilot(hX);
						}
						//AddToMessagesBox("Building neutral object.");
						else hX=BuildObject(BuildODF,0,Label);
					}
					else hX=BuildObject(BuildODF,build_team,Label); 
					if (hX) SetRandomHeadingAngle(hX);
				}

				// remove the marker
				RemoveObject(h1);

			}
		}
	}
}

void instantMission::LogOdfName(Handle h)
{
	char ODFName[32]; // at *least* 20 characters long.
	memset(ODFName,0,sizeof(ODFName)); // Do this *before*every* call 
	ODFName[0] = 0x01; 	//get the 'odf' field of the object class
	if (IsOdf(h,ODFName)) {
	#if defined	LOGFILE
		TIMEPRINT;
		TRACE1(" - ODF Name: %s \n\n", ODFName);
	#endif
	}
}


SubMission * BuildSubMission(void)
{
	return new instantMission();
}
