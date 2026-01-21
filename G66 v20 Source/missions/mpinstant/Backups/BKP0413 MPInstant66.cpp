//
//	Multiplayer Instant Action
//	Modified by "Natty Bumppo" April, 2003
//  Version 2.0, build 14
//	Original source code provided by Pandemic Studios.
//
//  Summary of Version 2.0 Modifications:
//  - Update with BZ2 v1.3 changes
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

/* InstantMission */
typedef unsigned long DWORD;
const int MAX_GOODIES=40;
//#define TEST_INSTANT 1


//const int myForce = 1;  //strat team size
//const int compForce = 2;  //computer team size
const int difficulty = 2;

// scav limit controls
const int MaxCPUScavs=15;	//###Patch1.4 - scav limitation
const int MinCPUScavs=8;	//###Patch1.4 - scav limitation

//new constants
const int CFG_ON = 0;		//###Version2.0
const int CFG_OFF = 1;		//###Version2.0
const int CFG_LOW = 1;		//###Version2.0
const int CFG_NORMAL = 2;	//###Version2.0
const int CFG_HIGH = 3;		//###Version2.0
const int SIDE_SCION = 1;	//###Version2.0
const int SIDE_ISDF = 2;	//###Version2.0

const int MAX_RDMNUMS = 10;			//###Version2.0
const int MAX_SCRAPPOOLS = 9;		//###Version2.0
const int MAX_SCRAPFLDS = 9;		//###Version2.0
const int MAX_MINEFLDS = 9;			//###Version2.0
const int MAX_JAKHERDS = 9;			//###Version2.0
const int MAX_RHINOHERDS = 9;		//###Version2.0
const int MAX_JAMMERS = 9;			//###Version2.0
const int MAX_GEYSERS = 9;			//###Version2.0

const int MAX_PATROL_UNITS = 16;
const int MAX_LEAD_UNITS = 16;
const int MAX_SURPLUS_UNITS = 32;
const int MAX_SERVICE_UNITS = 16;	//###Patch1.5
const int MAX_SUPPORT_UNITS = 48;
const int MAX_HUMAN_UNITS = 64;
const int MAX_HT_EXTRS = 8;			//###Version2.0
const int MAX_HT_GUNTWRS = 16;		//###Version2.0
//const int MAX_SUBVERT_UNITS = 16;	//###Version2.0
const int MAX_DELETE_UNITS = 8;		//###Version2.0

const int UPGRADE_NEVER = 0;
const int UPGRADE_SELDOM = 3;	//5 - ###Patch1.3
const int UPGRADE_OFTEN = 5;	//7 - ###Patch1.3
const int UPGRADE_FREQUENT = 7;	//9 - ###Patch1.3
const int UPGRADE_ALWAYS = 99;

//action intervals in tenths of seconds
const int ARRAY_CLEANUP = 9000;		//###Version2.0
const int PATROL_SWITCH = 6600;		//###Version2.0
const int BASE_PATROL_INT = 137;
const int PATROL_INT_STEP = 40;
const int BASE_BOMBER_INT = 4;
const int BASE_FURY_INT = 3;
const int BASE_LEADER_INT = 1341;	//671 - ###Version2.0
const int LEADER_INT_STEP = 220;
const int BASE_NOLEAD_INT = 93;
const int NOLEAD_INT_STEP = 20;
const int BASE_SURPLUS_INT = 229;
const int SURPLUS_INT_STEP = 60;
const int BASE_SERVICE_INT = 131;
const int SERVICE_INT_STEP = 20;
const int BASE_SURPRISE_INT = 5437;
const int SURPRISE_INT_STEP = 1241;
const int BASE_CONTRA_INT = 1131;
const int CONTRA_INT_STEP = 311;

//SelectTarget types:
const int GET_ANY = 0;
const int GET_BASE = 1;
const int GET_TOWER = 2;
const int GET_EXTR = 3;

//constants for IsOdfFormat and IsOdfTypeFormat
const int GET_CFG = 0;
const int GET_NAME = 1;
const int GET_GCFG = 2;

//new global variables
bool bWriteLog=false;
bool bColorsDone;
bool bImHosting;
bool bClientReady;

Handle hSubverter=NULL;	//###Version2.0

int *iSurplusptr;
int *iHTExtrptr;		//###Version2.0
int *iHTGTptr;			//###Version2.0
//int *iSubvertptr;		//###Version2.0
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
	AIPTypeA,
	AIPTypeC,	//Coup de Gras ###Version2.0
	AIPTypeE,	//Endgame
	AIPTypeL,
	AIPTypeS,
	MAX_AIP_TYPE,
};
const char *AIPTypeExtensions="0123acels"; // AIPType above is offset in this string table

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
	void SetCPUAIPlan(const int CPUSide,const int HumanSide,AIPType Type);

	// And set up extra race-specific vehicles at pathpoints in the map.
	void SetupExtraVehicles(void);
	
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
	void DispatchSurplusUnits(int TargetType);		//###Version2.0
	void DispatchLeaderUnits(int TargetType);		//###Version2.0
	void SelectEarlyAIP();							//###Version2.0
	void SprinkleScrap(char *PoolPoint, int iModulus, int iBaseCnt);	//###Version2.0
	void SprinkleScrap2(char *PoolPoint, int iScrapCnt);				//###Version2.0
	void ScatterMines(char *MinePoint, int iModulus, int iBaseCnt);		//###Version2.0
	void ScatterJaks(char *HerdPoint, int iModulus, int iBaseCnt);		//###Version2.0
	void ScatterRhinos(char *HerdPoint, int iModulus, int iBaseCnt);	//###Version2.0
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
		endgame,
		bSkillProgression,
		bSetPieces,
		bSubvertGrp,
		//bCustUnits,
		early_game,
		have_service,
		have_tech,		//###Version2.0
		have_antenna,	//###Version2.0
		have_train,		//###Version2.0
		HT_have_armory,	//###Version2.0
		bFuryOnAttack,
		bHTRecyPlaced,	//###Version2.0
		bHostIsReady,	//###Version2.0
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
		//hSubvertUnit[MAX_SUBVERT_UNITS+1],	//###Version2.0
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
		//iEQSwitch,
		//myextr_count,		//###Version2.0
		iAAThreshold,
		iBaseBomberInterval,
		iBomberAttackInterval,
		iBaseFuryInterval,
		iFuryAttackInterval,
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
		iCrateDrop,			//###Version2.0
		//iCurrentRdmNum,		//###Version2.0
		//iSubvertCnt,		//###Version2.0
		iStartWaitCnt,		//###Version2.0
		G66RandomNum[MAX_RDMNUMS],	//###Version2.0
		//iPoolSelector[9],	//###Version2.0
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

// And set up extra race-specific vehicles at pathpoints in the map.
void instantMission::SetupExtraVehicles(void)
{
	//PrintConsoleMessage("In SetupExtraVehicles");

	int pathCount;
	char **pathNames;
	GetAiPaths(pathCount, pathNames);
	unsigned long j,k;

	NumCPUScavs=0;	//###Patch1.4 - scav limitation

	//char szTmpStr[16] = {"\0"};
	//PrintConsoleMessage("Checking path names");
	//sprintf(szTmpStr, "Pathcount is %d",pathCount);
	//PrintConsoleMessage(szTmpStr);

	for (int i = 0; i < pathCount; ++i) {
		char *Label = pathNames[i];
		if(strncmp(Label,"mpi",3)==0) {
			// Starts with MPI. Process it.
			//PrintConsoleMessage("Found mpi path name");

			const int MaxODFLen=32;
			char ScionStuff[MaxODFLen+1];
			char ISDFStuff[MaxODFLen+1];

			// Prezap full string contents so we don't have to null-term later
			memset(ScionStuff,0,sizeof(ScionStuff));
			memset(ISDFStuff,0,sizeof(ISDFStuff));

			j=0;

			// Skip forward until an _
			while((Label[j] != '_') && (Label[j] != '\0'))
				j++;
			if(Label[j]=='\0')
				//PrintConsoleMessage("Misformat at Scion ODF name");
				continue; // Misformat! No _ found! Bail!

			//PrintConsoleMessage("Getting Scion ODF name");
			k=0;
			j++; // skip the _. Now, copy out scion stuff
			while((Label[j] != '_') && (Label[j] != '\0')) {
				if(k<MaxODFLen) {
					ScionStuff[k]=Label[j];
					k++;
				}
				j++;
			}

			if(Label[j]=='\0')
				//PrintConsoleMessage("Misformat at ISDF ODF name");
				continue; // Misformat! No _ found! Bail!

			//PrintConsoleMessage("Getting ISDF ODF name");
			k=0;
			j++; // skip the _. Now, copy out isdf stuff
			ISDFStuff[k]=Label[j]; // Compiler messup test?
			while((Label[j] != '_') && (Label[j] != '\0')) {
				if(k<MaxODFLen) {
					ISDFStuff[k]=Label[j];
					k++;
				}
				j++;
			}

			// For the CPU?
			if(strncmp(Label,"mpic",4)==0) {
				if (mySide==1) {  // CPU is Scion
					//PrintConsoleMessage("Building Scion unit");
					BuildObject(ScionStuff,comp_team,Label);
				}
				else {
					//PrintConsoleMessage("Building ISDF unit");
					BuildObject(ISDFStuff,comp_team,Label);
				}
			}
			else if(strncmp(Label,"mpih",4)==0) { // For the human side
				Handle h;
				if (HumanSide==SIDE_SCION)  // Human team is Scion
					h=BuildObject(ScionStuff,strat_team,Label);
				else
					h=BuildObject(ISDFStuff,strat_team,Label);
				
				//int grp=GetFirstEmptyGroup();			
				//SetGroup(h,grp);
				SetGroup(h,4);
			}
		}
	}
}


void instantMission::SetCPUAIPlan(const int CPUSide,const int HumanSide,AIPType Type)
{
	if(!CheckedSVar3) {
		CheckedSVar3=true;
		const char *Contents=GetVarItemStr("network.session.svar3");
		if(Contents[0]== '\0') 
			//UseCustomAIPs=false;
			strncpy(CustomAIPNameBase,"stock13_",sizeof(CustomAIPNameBase)-1);
		else {
			//UseCustomAIPs=true;
			//strncpy(CustomAIPNameBase,Contents,254);
			strncpy(CustomAIPNameBase,Contents,sizeof(CustomAIPNameBase)-1);
		}
	}

	if((Type<0) || (Type >=MAX_AIP_TYPE))
		Type=AIPType3; // Default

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
		TurretAISkill = GetVarItemInt("network.session.ivar17");
		if(TurretAISkill < CFG_LOW)
			TurretAISkill = CFG_LOW;
		else if(TurretAISkill > CFG_HIGH)
			TurretAISkill = CFG_HIGH;
		NonTurretAISkill = GetVarItemInt("network.session.ivar18");
		if(NonTurretAISkill < CFG_LOW)
			NonTurretAISkill = CFG_LOW;
		else if(NonTurretAISkill > CFG_HIGH)
			NonTurretAISkill = CFG_HIGH;

		CPUTurretAISkill = GetVarItemInt("network.session.ivar21");
		if(CPUTurretAISkill < CFG_LOW)
			CPUTurretAISkill = CFG_LOW;
		else if(CPUTurretAISkill > CFG_HIGH)
			CPUTurretAISkill = CFG_HIGH;
		CPUNonTurretAISkill = GetVarItemInt("network.session.ivar22");
		if(CPUNonTurretAISkill < CFG_LOW)
			CPUNonTurretAISkill = CFG_LOW;
		else if(CPUNonTurretAISkill > CFG_HIGH)
			CPUNonTurretAISkill = CFG_HIGH;

		myForce = GetVarItemInt("network.session.ivar23");
		if(myForce < CFG_LOW)
			myForce = CFG_LOW;
		else if(myForce > CFG_HIGH)
			myForce = CFG_HIGH;
		compForce = GetVarItemInt("network.session.ivar24");
		if(compForce < CFG_LOW)
			compForce = CFG_LOW;
		else if(compForce > CFG_HIGH)
			compForce = CFG_HIGH;


		// G66 variables  ###Version2.0
		G66DifficultyLvl = CFG_NORMAL;
		G66DifficultyLvl = GetVarItemInt("network.session.ivar30");
		if(G66DifficultyLvl<CFG_LOW)
			G66DifficultyLvl = CFG_LOW;
		else if(G66DifficultyLvl>CFG_HIGH)
			G66DifficultyLvl = CFG_HIGH;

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

		G66EarlyAIP = 0;
		G66EarlyAIP=GetVarItemInt("network.session.ivar38");
		if(G66EarlyAIP < 0)
			G66EarlyAIP = 0;
		else if(G66EarlyAIP > 3)
			G66EarlyAIP = 3;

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
		G66CPUAdvWeapons = GetVarItemInt("network.session.ivar45");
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
		TRACE("\nCPU Team Options \n");
		TRACE1("  ivar41 - G66CPUCombatSkill: %d\n", G66CPUCombatSkill);
		TRACE1("  ivar21 - CPUTurretAISkill: %d\n", CPUTurretAISkill);
		TRACE1("  ivar42 - G66CPUNonCmbtSkill: %d\n", G66CPUNonCmbtSkill);
		TRACE1("  ivar43 - G66CPUStartForce: %d\n", G66CPUStartForce);
		TRACE1("  ivar44 - G66CPUScrapBoost: %d\n", G66CPUScrapBoost);
		TRACE1("  ivar45 - G66CPUAdvWeapons: %s\n", (G66CPUAdvWeapons==0 ? "On" : "Off"));
		TRACE1("  ivar46 - G66CPUMineFields: %s\n", (G66CPUMineFields==0 ? "On" : "Off"));
		TRACE1("  ivar47 - G66RdmScrapPools: %s\n", (G66RdmScrapPools==0 ? "On" : "Off"));
		TRACE1("  ivar48 - G66RdmScrapFields: %s\n", (G66RdmScrapFields==0 ? "On" : "Off"));
		TRACE1("  ivar49 - G66RdmFauna: %s\n", (G66RdmFauna==0 ? "On" : "Off"));
		TRACE("\nOther Options \n");
		TRACE1("  ivar38 - G66EarlyAIP: %d\n", G66EarlyAIP);
		TRACE1("  ivar39 - G66Quakes: %s\n", (G66Quakes==0 ? "On" : "Off"));
	#endif
	////////////////////////////////////////

	start_done=false;
	time_count=1;
	inspect_bunker=false;
	second_objective=false;
	post_bunker=1;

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
	late_game=false;
	have_armory=false;
	HT_have_armory=false;	//###Version2.0
	//myextr_count=0;
	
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
	endgame=false;
	bHostIsReady=false;
	bFuryOnAttack=false;
	bColorsDone=false;
	bHTRecyPlaced=false;
	bSubvertGrp=false;

	early_game=true;
	have_service=false;
	have_tech=false;
	have_antenna=false;
	
	iSiegeDelay=450;	//###Patch1.3
	iCrateDrop=1;		//###Version2.0
	iStartWaitCnt=0;	//###Version2.0

	iSurplusptr = hSurplusUnit;
	iHTExtrptr = hHTExtr;
	iHTGTptr = hHTGunTwr;
	//iSubvertptr = hSubvertUnit;	//###Version2.0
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
	//for (iX=0; iX<MAX_SUBVERT_UNITS; ++iX) {
	//	*(iSubvertptr + iX)=NULL;
	//}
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
	if (G66DifficultyLvl>CFG_LOW) bSetPieces = true;
	//if (G66DifficultyLvl>CFG_LOW) bCustUnits = true;

	//reset the anti-assault threshold
	switch (G66DifficultyLvl) {
	case CFG_LOW:		iAAThreshold=4;		break;
	case CFG_NORMAL:	iAAThreshold=3;		break;
	case CFG_HIGH:		iAAThreshold=2;		break;
	default:			iAAThreshold=3;		break;
	}
	
	#if defined	LOGFILE
		TRACE1("  iAAThreshold: %d\n", iAAThreshold);
	#endif

	//###Version2.0
	switch (G66DifficultyLvl) {
	case CFG_LOW:		iSBinterval = 125;	break;
	case CFG_NORMAL:	iSBinterval = 100;	break;
	case CFG_HIGH:		iSBinterval = 85;	break;
	default:			iSBinterval = 100;	break;
	}

	switch (G66DifficultyLvl) {
	case CFG_LOW:		iUpgradeModulus = UPGRADE_SELDOM;	break;
	case CFG_NORMAL:	iUpgradeModulus = UPGRADE_OFTEN;	break;
	case CFG_HIGH:		iUpgradeModulus = UPGRADE_FREQUENT;	break;
	default:			iUpgradeModulus = UPGRADE_OFTEN;	break;	//###Patch1.3
	}

	//set siege delay and distance
	switch (G66DifficultyLvl) {
	case CFG_LOW:		iSiegeDelay=550; fSiegeDistance=260.0f; break;  //300
	case CFG_NORMAL:	iSiegeDelay=400; fSiegeDistance=300.0f; break;  //320
	case CFG_HIGH:		iSiegeDelay=350; fSiegeDistance=320.0f; break;  //340
	default:			iSiegeDelay=400; fSiegeDistance=300.0f; break;  //320
	}

	hBomber=NULL;
	iBomberAttackInterval = BASE_BOMBER_INT * 2;
	iFuryAttackInterval = BASE_FURY_INT * 2;

	iBaseBomberInterval = BASE_BOMBER_INT * ((CFG_HIGH+1) - G66DifficultyLvl);
	iBaseFuryInterval = BASE_FURY_INT * ((CFG_HIGH+1) - G66DifficultyLvl);
	iLeaderInterval = BASE_LEADER_INT + (LEADER_INT_STEP * (CFG_HIGH - G66DifficultyLvl));
	iPatrolInterval = BASE_PATROL_INT + (PATROL_INT_STEP * (CFG_HIGH - G66DifficultyLvl));
	iServiceInterval = BASE_SERVICE_INT + (SERVICE_INT_STEP * (CFG_HIGH - G66DifficultyLvl));
	iSurplusInterval = BASE_SURPLUS_INT + (SURPLUS_INT_STEP * (CFG_HIGH - G66DifficultyLvl));
	iSurpriseInterval = (BASE_SURPRISE_INT*2) + (SURPRISE_INT_STEP * (CFG_HIGH - G66DifficultyLvl));
	
	bSkillProgression = false;
	if (G66HTCmbtSkillPrg==CFG_ON) bSkillProgression = true;

	myGoal=2;
	NumHumans=CountPlayers();
}


// Note: within this AddObject() function body, *NEVER* call
// RemoveObject(h), i.e. what was passed in. That *will* cause
// problems. If you must delete it, stash that Handle somewhere,
// and call RemoveObject next Execute() cycle.  --NM (9/30/2002)
void instantMission::AddObject(Handle h,bool IsStartingVehicles)
{

	Handle hTarget;
	Handle hAttacker;
	Handle hAntiBomber;
	int iX;
	
	int *iPatrolptrX;
	int *iLeadptrX;
	int *iServiceptrX;
	int *iSupportptrX;
	int *iHumanptrX;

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

#if 0 //def _DEBUG
		SetCurHealth(h,1);
		SetMaxHealth(h,1);
		SetCurAmmo(h,1);
		SetMaxAmmo(h,1);
#endif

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

		//###Version2.0
		//if ((IsOdfTypeFormat(h,"vscav",GET_CFG)) 
		//	|| (IsOdfTypeFormat(h,"vserv",GET_CFG))) 
		if ((strnicmp(ODFName+1,"vscav",5) == 0)
			|| (strnicmp(ODFName+1,"vserv",5) == 0))
		{
			SetSkill(h,G66CPUNonCmbtSkill);
		}

		//###Version2.0
		//count computer team extractors
		//if(IsOdfTypeFormat(h,"bscav", GET_CFG)) myextr_count++;

		//###Patch1.4
		// Scav cleanup code suggested by Nathan Mates 7/20/01:
		//if (IsOdfTypeFormat(h,"vscav",GET_CFG))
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
						//((IsOdf(CPUScavList[i],"ivscav")) ||
						//(IsOdf(CPUScavList[i],"fvscav")))) 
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
		//if ((IsOdfFormat(h,"ibrtow",GET_CFG))		//###Version2.0
		//	|| (IsOdfFormat(h,"fvrpod",GET_CFG))) 
		if ((strnicmp(ODFName,"ibrtow",6) == 0)
			|| (strnicmp(ODFName,"fbrspir",7) == 0)
			|| (strnicmp(ODFName,"fvrpod",6) == 0))
		{
			SetSkill(h,3);
		}
		//else if ((IsOdfFormat(h,"ivrckt",GET_CFG)) 
		//	|| (IsOdfFormat(h,"fvarch",GET_CFG))) 
		else if ((strnicmp(ODFName,"ivrckt",6) == 0)
			|| (strnicmp(ODFName,"fvarch",6) == 0))
		{
			if (late_game || siege_on || endgame) {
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
		
		//if ((IsOdfFormat(h,"ibsbay",GET_CFG)) 
		//	|| (IsOdfFormat(h,"fbdowe",GET_CFG))) 
		if ((strnicmp(ODFName,"ibsbay",6) == 0)
			|| (strnicmp(ODFName,"fbdowe",6) == 0))
		{
			have_service = true;
		}

		//if ((IsOdfFormat(h,"ibtcen",GET_CFG)) 
		//	|| (IsOdfFormat(h,"fbover",GET_CFG))) 
		else if ((strnicmp(ODFName,"ibtcen",6) == 0)
			|| (strnicmp(ODFName,"fbover",6) == 0))
		{
			hTechCtr = h;
			have_tech = true;
		}

		//if ((IsOdfFormat(h,"ibarmo",GET_CFG)) 
		//	|| (IsOdfFormat(h,"fbstro",GET_CFG))) 
		else if ((strnicmp(ODFName,"ibarmo",6) == 0)
			|| (strnicmp(ODFName,"fbstro",6) == 0))
		{
			have_armory = true;
		}

		//if (IsOdfFormat(h,"ibtrain",GET_CFG)) 
		else if (strnicmp(ODFName,"ibtrain",7) == 0)
		{
			have_train = true;
		}

		else if (strnicmp(ODFName,"fbantm",6) == 0)
		{
			hTechCtr = h;
			have_antenna = true;
		}

		/////////////////////
		// WEAPON UPGRADES
		/////////////////////
		if (have_armory) {
			//if ((IsOdfFormat(h,"ivtank66",GET_CFG))) 
				//|| (IsOdfFormat(h,"ivtank66a",GET_NAME))		//###Version2.0
				//|| (IsOdfFormat(h,"ivtank66p",GET_NAME))		//###Version2.0
				//|| (IsOdfFormat(h,"ivtank66s",GET_NAME))) 	//###Version2.0
			if (strnicmp(ODFName,"ivtank",6) == 0)
			{
				//GiveWeapon(h,"gchain_c");
				GiveWeapon(h,"gchaingn66c");
				if (late_game) {
					GiveWeapon(h,"gplasma_c");
				}
				else {
					GiveWeapon(h,"gspstab_c");
				}
			}

			//else if ((IsOdfFormat(h,"ivltank",GET_CFG))) 
				//|| (IsOdfFormat(h,"ivltank66",GET_NAME))		//###Version2.0
				//|| (IsOdfFormat(h,"ivltank66p",GET_NAME))		//###Version2.0
				//|| (IsOdfFormat(h,"ivltank66s",GET_NAME))) 	//###Version2.0
			else if (strnicmp(ODFName,"ivltank",7) == 0)
			{
				GiveWeapon(h,"gshadow_c");
				if (siege_on || late_game || endgame) {
					GiveWeapon(h,"gatstab_c");
				}
			}

			//else if ((IsOdfFormat(h,"ivscout66",GET_CFG))) 
				//|| (IsOdfFormat(h,"ivscout66p",GET_NAME))		//###Version2.0
				//|| (IsOdfFormat(h,"ivscout66s",GET_NAME))) 	//###Version2.0
			else if (strnicmp(ODFName,"ivscout",7) == 0)
			{
				if (late_game) {
					//GiveWeapon(h,"glaser_c");
					GiveWeapon(h,"glaser66c");
				}
				else {
					//GiveWeapon(h,"gchain_c");
					GiveWeapon(h,"gchaingn66c");
				}
				if ((G66DifficultyLvl>CFG_HIGH) && (G66CPUAdvWeapons==CFG_ON)) {
					GiveWeapon(h,"gfountain");
				}
				else {
					GiveWeapon(h,"gproxmin");
				}
			}

			//else if ((IsOdfFormat(h,"ivmisl",GET_CFG))) 
				//|| (IsOdfFormat(h,"ivmisl66p",GET_NAME))		//###Version2.0
				//|| (IsOdfFormat(h,"ivmisl66s",GET_NAME))) 	//###Version2.0
			else if (strnicmp(ODFName,"ivmisl",6) == 0)
			{
				if (late_game) {
					GiveWeapon(h,"gheatrkt_c");
				}
				else {
					GiveWeapon(h,"gshadow_c");
				}
			}

			//else if (IsOdfFormat(h,"ivturr",GET_CFG)) 
			else if (strnicmp(ODFName,"ivturr",6) == 0)
			{
				//GiveWeapon(h,"gchain_c");
				GiveWeapon(h,"gchaingn66a");
			}

			//else if ((IsOdfFormat(h,"ivrckt",GET_CFG))) 
				//|| (IsOdfFormat(h,"ivrckt66a",GET_NAME))		//###Version2.0
				//|| (IsOdfFormat(h,"ivrckt66s",GET_NAME))) 	//###Version2.0
			else if (strnicmp(ODFName,"ivrckt",6) == 0)
			{
				if (siege_on || late_game || endgame) {
					GiveWeapon(h,"gfafmsl_c");
				}
				else {
					if ((iUpgradeModulus>UPGRADE_NEVER)
						&& ((GetNextRdmNum(0)%iUpgradeModulus)>1)) {
						GiveWeapon(h,"gheatrkt_c");
					}
				}
			}

			//else if (IsOdfFormat(h,"ivintc",GET_CFG)) 
			else if (strnicmp(ODFName,"ivintc",6) == 0)
			{
				GiveWeapon(h,"grktbomb_c");
			}

			//else if ((IsOdfFormat(h,"ivatank",GET_CFG))) 
				//|| (IsOdfFormat(h,"ivatank66a",GET_NAME))		//###Version2.0
				//|| (IsOdfFormat(h,"ivatank66s",GET_NAME))) 	//###Version2.0
			else if (strnicmp(ODFName,"ivatank",7) == 0)
			{
				//GiveWeapon(h,"gmortar");
				if ((iUpgradeModulus>UPGRADE_NEVER) 
					&& (G66CPUAdvWeapons==CFG_ON)
					&& ((GetNextRdmNum(0)%iUpgradeModulus)>1)) {
					GiveWeapon(h,"ghelion_a");
				}
				else if (siege_on || endgame) {
					GiveWeapon(h,"gspstab_a");
				}
			}

			//###Version2.0
			//give siege tank the siege cannon
			//else if (IsOdfFormat(h,"ivstank66x",GET_NAME)) 
			else if (strnicmp(ODFName,"ivstank66x",10) == 0)
			{
				if ((G66DifficultyLvl>CFG_NORMAL) && (G66CPUAdvWeapons==CFG_ON)) {
					GiveWeapon(h,"gsgcann");
				}
			}

			//else if ((IsOdfFormat(h,"ivwalk",GET_CFG))) 
				//|| (IsOdfFormat(h,"ivwalk66a",GET_NAME))		//###Version2.0
				//|| (IsOdfFormat(h,"ivwalk66s",GET_NAME))) 	//###Version2.0
			else if (strnicmp(ODFName,"ivwalk",6) == 0)
			{
				if ((G66DifficultyLvl>CFG_HIGH) && (G66CPUAdvWeapons==CFG_ON)) {
					GiveWeapon(h,"gtechnox_c");
				}
				else if ((iUpgradeModulus>UPGRADE_NEVER) 
					&& (G66CPUAdvWeapons==CFG_ON)
					&& ((GetNextRdmNum(0)%iUpgradeModulus)>1)) {
					GiveWeapon(h,"ghelion_c");
				}
				else if (siege_on || endgame) {
					GiveWeapon(h,"gplasma_c");
				}
			}

			else if (strnicmp(ODFName,"ivltwalk",8) == 0)
			{
				if ((iUpgradeModulus>UPGRADE_NEVER)
					&& ((GetNextRdmNum(0)%iUpgradeModulus)>1)) {
					//GiveWeapon(h,"glaser_c");
					GiveWeapon(h,"glaser66c");
				}
			}

			//else if ((IsOdfFormat(h,"fvscout",GET_CFG))) 
				//|| (IsOdfFormat(h,"fvscout66p",GET_NAME))		//###Version2.0
				//|| (IsOdfFormat(h,"fvscout66s",GET_NAME))) 	//###Version2.0
			else if (strnicmp(ODFName,"fvscout",7) == 0)
			{
				if(HumanSide==SIDE_SCION) { // Human team is Scion
					if (early_game)
						GiveWeapon(h,"gshield");
					else
						GiveWeapon(h,"gabsorb");
				}
				else { //Human team is ISDF
					if (have_antenna && early_game) 
						GiveWeapon(h,"gdeflect");
					else
						if (have_service)
							GiveWeapon(h,"gshield");
						else
							GiveWeapon(h,"gabsorb");
				}
				if (siege_on || endgame) {
					GiveWeapon(h,"garc_c");
				}
				else if (late_game) {
					if ((iUpgradeModulus>UPGRADE_NEVER)
						&& (G66CPUAdvWeapons==CFG_ON)
						&& ((GetNextRdmNum(0)%iUpgradeModulus)>0)) {
						GiveWeapon(h,"gactnc_c");
					}
					else {
						GiveWeapon(h,"garc_c");
					}
				}
				if (G66DifficultyLvl>CFG_HIGH) {
					GiveWeapon(h,"gfountain");
				}
				else if (siege_on || late_game || endgame) {
					GiveWeapon(h,"gseeker");
				}
			}

			//else if (IsOdfFormat(h,"fvturr",GET_CFG)) 
			else if (strnicmp(ODFName,"fvturr",6) == 0)
			{
				if (late_game) {
					GiveWeapon(h,"glock_a");
				}
			}

			//else if ((IsOdfFormat(h,"fvsent66",GET_CFG))) 
				//|| (IsOdfFormat(h,"fvsent66p",GET_NAME))		//###Version2.0
				//|| (IsOdfFormat(h,"fvsent66s",GET_NAME))) 	//###Version2.0
			else if (strnicmp(ODFName,"fvsent",6) == 0)
			{
				//GiveWeapon(h,"ggauss_c");
				GiveWeapon(h,"ggaussg66c");
				if(HumanSide==SIDE_SCION) { // Human team is Scion
					if (early_game)
						GiveWeapon(h,"gshield");
					else
						GiveWeapon(h,"gabsorb");
				}
				else { //Human team is ISDF
					if (have_antenna && early_game) 
						GiveWeapon(h,"gdeflect");
					else
						if (have_service)
							GiveWeapon(h,"gshield");
						else
							GiveWeapon(h,"gabsorb");
				}
			}

			//else if ((IsOdfFormat(h,"fvarch",GET_CFG))) 
				//|| (IsOdfFormat(h,"fvarch66s",GET_NAME))) 	//###Version2.0
			else if (strnicmp(ODFName,"fvarch",6) == 0)
			{
				if (HumanSide==SIDE_ISDF) {  // Human team is ISDF
					if (have_antenna && early_game) 
						GiveWeapon(h,"gdeflect");
					else
						if (have_service)
							GiveWeapon(h,"gshield");
						else
							GiveWeapon(h,"gabsorb");
				}
				else {  // Human team is Scion
					if (early_game)
						GiveWeapon(h,"gshield");
					else
						GiveWeapon(h,"gabsorb");
				}
			}

			//else if ((IsOdfFormat(h,"fvatank66",GET_CFG))) 
				//|| (IsOdfFormat(h,"fvatank66a",GET_NAME))		//###Version2.0
				//|| (IsOdfFormat(h,"fvatank66s",GET_NAME))) 	//###Version2.0
			else if (strnicmp(ODFName,"fvatank",7) == 0)
			{
				if ((G66DifficultyLvl>CFG_HIGH) && (G66CPUAdvWeapons==CFG_ON)) {
					GiveWeapon(h,"gtechnox_c");
					GiveWeapon(h,"gqteps66c");
				}
				else if ((iUpgradeModulus>UPGRADE_NEVER) 
					&& (G66CPUAdvWeapons==CFG_ON)
					&& ((GetNextRdmNum(0)%iUpgradeModulus)>2)) {
					GiveWeapon(h,"gomburst2_c");
					GiveWeapon(h,"ggaussg66c");
				}
				else if (siege_on || endgame) {
					GiveWeapon(h,"gsonic_c");
				}
			}

			//else if ((IsOdfFormat(h,"fvwalk",GET_CFG))) 
				//|| (IsOdfFormat(h,"fvwalk66a",GET_NAME))		//###Version2.0
				//|| (IsOdfFormat(h,"fvwalk66s",GET_NAME))) 	//###Version2.0
			else if (strnicmp(ODFName,"fvwalk",6) == 0)
			{
				if ((iUpgradeModulus>UPGRADE_NEVER) 
					&& (G66CPUAdvWeapons==CFG_ON)
					&& ((GetNextRdmNum(0)%iUpgradeModulus)>1)) {
					if (late_game) {
						GiveWeapon(h,"gshower_a");
					}
					else {
						GiveWeapon(h,"gvenom_a");
					}
				}
			}
			else if (strnicmp(ODFName,"fvwalk66s",9) == 0) 
			{
				GiveWeapon(h,"gzapgn66a");
			}

			//else if (IsOdfFormat(h,"fvartl",GET_CFG)) 
			else if (strnicmp(ODFName,"fvartl",6) == 0)
			{
				if (late_game) {
					if ((iUpgradeModulus>UPGRADE_NEVER)
						&& (G66CPUAdvWeapons==CFG_ON)
						&& ((GetNextRdmNum(0)%iUpgradeModulus)>1)) {
						GiveWeapon(h,"ghypoxis");
					}
				}
				else if (anti_assault) {
					if ((iUpgradeModulus>UPGRADE_NEVER)
						&& ((GetNextRdmNum(0)%iUpgradeModulus)>1)) {
						GiveWeapon(h,"ggasmrta");
					}
				}
			}

			//else if ((IsOdfFormat(h,"fvltank",GET_CFG))) 
				//|| (IsOdfFormat(h,"fvltank66",GET_NAME))		//###Version2.0
				//|| (IsOdfFormat(h,"fvltank66p",GET_NAME))		//###Version2.0
				//|| (IsOdfFormat(h,"fvltank66s",GET_NAME))) 	//###Version2.0
			else if (strnicmp(ODFName,"fvltank",7) == 0)
			{
				//if (GetNextRdmNum(0)%2==0) GiveWeapon(h,"ggauss_c");
				//else GiveWeapon(h,"gzapgun_c");
				if (GetNextRdmNum(0)%2==0) GiveWeapon(h,"ggaussg66c");
				else GiveWeapon(h,"gzapgn66c");
				if (HumanSide==SIDE_ISDF) {  // Human team is ISDF
					if (have_antenna && early_game) 
						GiveWeapon(h,"gdeflect");
					else
						if (have_service)
							GiveWeapon(h,"gshield");
						else
							GiveWeapon(h,"gabsorb");
				}
				else { //Human team is Scion
					if (early_game)
						GiveWeapon(h,"gshield");
					else
						GiveWeapon(h,"gabsorb"); 
				} 
			}
			
			//else if ((IsOdfFormat(h,"fvtank66",GET_CFG))) 
				//|| (IsOdfFormat(h,"fvtank66a",GET_NAME))		//###Version2.0
				//|| (IsOdfFormat(h,"fvtank66p",GET_NAME))		//###Version2.0
				//|| (IsOdfFormat(h,"fvtank66s",GET_NAME))) 	//###Version2.0
			else if (strnicmp(ODFName,"fvtank",6) == 0)
			{
				if (G66CPUAdvWeapons==CFG_ON) {
					//GiveWeapon(h,"gomburst2_c");
					if ((GetNextRdmNum(0)%iUpgradeModulus)>1) {
						GiveWeapon(h,"gshower_c");
						GiveWeapon(h,"gqteps66c");
					}
					else {
						GiveWeapon(h,"gxenonstr");
						GiveWeapon(h,"ggaussg66c");
					}
				}
				else {
					GiveWeapon(h,"garc_c");
					GiveWeapon(h,"gzapgn66c");
				}
				if (HumanSide==SIDE_ISDF) {  // Human team is ISDF
					if (have_antenna && early_game) 
						GiveWeapon(h,"gdeflect");
					else
						if (have_service)
							GiveWeapon(h,"gshield");
						else
							GiveWeapon(h,"gabsorb");
				}
				else { //Human team is Scion
					if (early_game)
						GiveWeapon(h,"gshield");
					else
						GiveWeapon(h,"gabsorb"); 
				} 
			} 
		}
		else {
			// no armory
			if ((strnicmp(ODFName,"ivtank",6) == 0)
			|| (strnicmp(ODFName,"ivscout",7) == 0)) {
				GiveWeapon(h,"gminigun66c");
			}
			else if (strnicmp(ODFName,"ivturr",6) == 0) {
				if ((!start_done) && (G66DifficultyLvl>CFG_LOW)) GiveWeapon(h,"gchaingn66a");
				else GiveWeapon(h,"gminigun66a");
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
		/////////////////////////
		// END WEAPON UPGRADES
		/////////////////////////

		//Track Subversion Units
		if (bSubvertGrp) {
			//if ((IsOdfFormat(h,"xvsat66x",GET_NAME)) 
			//	|| (IsOdfFormat(h,"fvatank66x",GET_NAME))) 
			if ((strnicmp(ODFName,"xvsat66x",8) == 0)
				|| (strnicmp(ODFName,"fvatank66x",10) == 0))
			{
				/////////////////////////////////////////////
				//single subverter only
				hSubverter = h;
				GiveWeapon(h,"gsubvert3_c");
			#if defined	LOGFILE
				TIMEPRINT;
				TRACE(" - Subversion Unit Added \n");
				LogOdfName(h);
			#endif
				/////////////////////////////////////////////
				/*
				for (iX=0; iX<MAX_SUBVERT_UNITS; ++iX) {
					if (*(iSubvertptr+iX)==NULL) {
						*(iSubvertptr+iX)=h;
						iSubvertCnt++;
						GiveWeapon(h,"gsubvert_c");
						//AddToMessagesBox("Tracking Subversion Unit");
					#if defined	LOGFILE
						TIMEPRINT;
						TRACE(" - Tracking Subversion Unit \n");
						LogOdfName(h);
					#endif
						break;
					}
				}
				if (iX>=MAX_SUBVERT_UNITS) {
				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Subverter Array Full, Not Tracking Unit as Subverter \n");
				#endif
				}*/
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
		//else if (IsOdfTypeFormat(h,"vserv", GET_CFG)) 
		//else if (IsOdfTypeFormat(h,"vserv66s", GET_NAME)) 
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
		//else if (IsOdfFormat(h,"ivbomb", GET_CFG)) 
		else if (strnicmp(ODFName,"ivbomb",6) == 0)
		{
			hTarget = SelectTarget(GET_ANY);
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
		//if ((IsOdfTypeFormat(h,"brecy_m", GET_NAME)) 
		//	|| (IsOdfTypeFormat(h,"brecy_m66m", GET_NAME)))		//###Patch1.3
		if (strnicmp(ODFName+1,"brecy",5) == 0)
		{
			SelectEarlyAIP();	//###Version2.0
			bHTRecyPlaced=true;
		#if defined	LOGFILE
			TIMEPRINT;
			TRACE(" - Human Recycler Placed \n");
		#endif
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
				GiveWeapon(h,"gminigun66c");
			}
			else if (strnicmp(ODFName,"ivturr",6) == 0) {
				GiveWeapon(h,"gminigun66a");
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
			//SetSkill(h,3-difficulty);
			//SetSkill(h,2);

			//if (bSkillProgression) {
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

			//int grp=GetFirstEmptyGroup();			
			//SetGroup(h,grp);
			//}
			//else {
			//	SetSkill(h,G66HTCombatSkill);
			//}
		}
		//else if ((IsOdfTypeFormat(h,"vscav",GET_CFG)) 
		//	|| (IsOdfTypeFormat(h,"vserv",GET_CFG))) 
		else if ((strnicmp(ODFName+1,"vscav",5) == 0)
			|| (strnicmp(ODFName+1,"vserv",5) == 0))
		{
			SetSkill(h,G66HTNonCmbtSkill);
		}
		//else if ((IsOdfFormat(h,"ibrtow",GET_CFG))		//###Version2.0
		//	|| (IsOdfFormat(h,"fvrpod",GET_CFG))		//###Version2.0
		//	|| (IsOdfFormat(h,"fvartl",GET_CFG)))		//###Version2.0
		else if ((strnicmp(ODFName,"ibrtow",6) == 0)
			|| (strnicmp(ODFName,"fbrspir",7) == 0)
			|| (strnicmp(ODFName,"fvrpod",6) == 0)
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
		//if ((IsOdfFormat(h,"ibgtow",GET_CFG)) 
		//	|| (IsOdfFormat(h,"ibrtow",GET_CFG))
		//	|| (IsOdfFormat(h,"fbspir",GET_CFG))) 
		if ((strnicmp(ODFName,"ibgtow",6) == 0)
			|| (strnicmp(ODFName,"ibrtow",6) == 0)
			|| (strnicmp(ODFName,"fbspir",6) == 0))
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
		//else if ((IsOdfTypeFormat(h,"bscav",GET_CFG)) 
		//	|| (IsOdfTypeFormat(h,"bscup",GET_CFG))) 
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

		// artillery and bomber late game test
		//if ((IsOdf(h,"fvartl")) || (IsOdf(h,"ivbomb"))) {
		//else if (IsOdfFormat(h,"ivbomb",GET_CFG)) 
		else if (strnicmp(ODFName,"ivbomb",6) == 0)
		{
			//if human team builds bomber start sending Furies for Scions
			if (mySide==SIDE_SCION) {
				if (!bFuryOnAttack) {
					hTarget = GetObjectByTeamSlot(strat_team, DLL_TEAM_SLOT_BOMBERBAY);
					if (IsAround(hTarget)) {
						bFuryOnAttack = true;
						//AddToMessagesBox("Furies are Attacking!");
					#if defined	LOGFILE
						TIMEPRINT;
						TRACE(" - Furies are Attacking!\n");
					#endif
						if (hAttacker=BuildObject("fvsav",comp_team,"furyspwn")) {
							Attack(hAttacker,hTarget);
						}

						if ((GetNextRdmNum(0)%5)>0) {
							if (hAttacker=BuildObject("fvsav",comp_team,"furyspwn")) {
								hTarget = SelectTarget(GET_ANY);
								Attack(hAttacker,hTarget);
							}
						}
						iFuryAttackInterval = time_count + ((GetNextRdmNum(1)%7 + iBaseFuryInterval)*600 + (GetNextRdmNum(2)%30)*10);
					}
				}
			}

			if (early_game) {
			//if ((!siege_on) && (!anti_assault) && (!late_game) {
				//////////////////////////////
				//SWITCH TO LATE-GAME AIP FILE
				//////////////////////////////
				late_game=true;
				anti_assault=false;
				early_game=false;
				siege_on=false;
				
				//AddToMessagesBox("Switching to Late-Game AIP");
				DispatchLeaderUnits(GET_BASE);	//###Version2.0
				DispatchSupportUnits(GET_BASE);	//###Version2.0
				DispatchSurplusUnits(GET_BASE);	//###Version2.0

				//hTarget = GetObjectByTeamSlot(strat_team,DLL_TEAM_SLOT_RECYCLER);
				//if (!IsAround(hTarget)) {
				if (!IsAround(recycler)) {
				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Human Team Bomber built, switching to Cous de Gras AIP\n");
				#endif
					SetCPUAIPlan(mySide,HumanSide,AIPTypeC);
				}
				else {
				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Human Team Bomber built, switching to late-game AIP\n");
				#endif
					SetCPUAIPlan(mySide,HumanSide,AIPTypeL);
				}

				if (mySide==SIDE_SCION) {
					if (hAntiBomber = BuildObject("fvartlef",comp_team,"build2")) {
						Goto(hAntiBomber,"artlef3");
					}
				}
				else {
					if (hAntiBomber=BuildObject("ivrckt",comp_team,"build1")) {
						Goto(hAntiBomber,"holdtrt3");
					}
				}
			}
		}
		
		//count assault vehicles for anti-assault threshold
		//else if ((IsOdfTypeFormat(h,"vatank",GET_CFG)) 
		//	|| (IsOdfTypeFormat(h,"vwalk",GET_CFG))) 
		else if ((strnicmp(ODFName+1,"vatank",6) == 0)
			|| (strnicmp(ODFName+1,"vwalk",5) == 0))
		{
			assault_counter++;
		#if defined	LOGFILE
			TIMEPRINT;
			TRACE1(" - Assault Counter Increased: %d\n", assault_counter);
			LogOdfName(h);
		#endif
		}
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
	//int iAttackPathChoice;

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
	//int *iSubvertptrZ;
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
		//include Attila, Titan for assault counter
		//if ((IsOdfTypeFormat(h,"vatank",GET_CFG)) 
		//	|| (IsOdfTypeFormat(h,"vwalk",GET_CFG))) 
		if ((strnicmp(ODFName+1,"vatank",6) == 0)
			|| (strnicmp(ODFName+1,"vwalk",5) == 0)) 
		{
			--assault_counter;
		#if defined	LOGFILE
			TIMEPRINT;
			TRACE1(" - Assault Counter Decreased: %d\n", assault_counter);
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
		//if (bSkillProgression)		//###Patch1.3
		//{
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
		//}

		//###Version2.0
		//delete units from gun tower array
		//move last unit in array to open slot
		//if ((IsOdfFormat(h,"ibgtow", GET_CFG)) 
		//	|| (IsOdfFormat(h,"ibrtow", GET_CFG)) 
		//	|| (IsOdfFormat(h,"fbspir", GET_CFG))) 
		if ((strnicmp(ODFName,"ibgtow",6) == 0)
			|| (strnicmp(ODFName,"ibrtow",6) == 0)
			|| (strnicmp(ODFName,"fbspir",6) == 0))	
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
		//else if ((IsOdfTypeFormat(h,"bscav", GET_CFG)) 
		//	|| (IsOdfTypeFormat(h,"bscup", GET_CFG))) 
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
		//if ((IsOdfFormat(h,"ibarmo",GET_CFG)) 
		//	|| (IsOdfFormat(h,"fbstro",GET_CFG))) 
		if ((strnicmp(ODFName,"ibarmo",6) == 0)
			|| (strnicmp(ODFName,"fbstro",6) == 0))
		{
			have_armory = false;
		}

		//else if ((IsOdfFormat(h,"ibsbay",GET_CFG)) 
		//	|| (IsOdfFormat(h,"fbdowe",GET_CFG))) 
		else if ((strnicmp(ODFName,"ibsbay",6) == 0)
			|| (strnicmp(ODFName,"fbdowe",6) == 0))
		{
			have_service = false;
		}

		//else if ((IsOdfFormat(h,"ibtcen",GET_CFG)) 
		//	|| (IsOdfFormat(h,"fbover",GET_CFG))) 
		else if ((strnicmp(ODFName,"ibtcen",6) == 0)
			|| (strnicmp(ODFName,"fbover",6) == 0))
		{
			have_tech = false;
		}

		//else if (IsOdfFormat(h,"ibtrain",GET_CFG)) 
		else if (strnicmp(ODFName,"ibtrain",7) == 0)
		{
			have_train = false;
		}

		else if (strnicmp(ODFName,"fbantm",6) == 0)
		{
			have_antenna = false;
		}

		//###Version2.0
		//subtract computer team extractors
		//else if(IsOdfTypeFormat(h,"bscav", GET_CFG)) --myextr_count;

		//remove deleted units from service array
		//move the last unit in the array to the opened slot
		//|| (IsOdfTypeFormat(h,"vserv66s", GET_NAME))) 	//###Version2.0
		//else if ((IsOdfTypeFormat(h,"vserv",GET_CFG))) 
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

		//remove deleted units from subverter array
		//move the last unit in the array to the opened slot
		/*
		else if (bSubvertGrp) 
		{
			bFoundIt=false;
			for (iX=0; iX<MAX_SUBVERT_UNITS; ++iX) 
			{
				//look for the deleted unit
				if (*(iSubvertptr+iX)==h) 
				{
					//clear the deleted unit's slot
					*(iSubvertptr+iX)=NULL;
					iSubvertptrZ=(iSubvertptr+iX);
					--iSubvertCnt;
					bFoundIt=true;
				}
				//look for the last unit
				else if (*(iSubvertptr+iX)==NULL) 
				{
					//move the last unit to the open slot
					if (bFoundIt) 
					{
						*iSubvertptrZ=*(iSubvertptr+(iX-1));
						*(iSubvertptr+(iX-1))=NULL;
						break;
					}
				}
			}
		}*/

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
			 && (GetTeamNum(h)==comp_team) && (!IsPerson(h)))
		{
			SetTeamNum(h, 0);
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

	DoGenericStrategy(TeamIsSetUp, RecyclerHandles);
}


int Rand(void)
{
	return (int)GetRandomFloat(32768);
}


void instantMission::DoGenericStrategy(bool *TeamIsSetUp, Handle *RecyclerHandles)
{
//#ifdef BLAHXBLAH
//	int a;

	bool bFoundIt;
	bool bSkipIt;

	Handle hX;
	Handle hTarget;
	Handle hAttacker;
	Handle hNearestEnemy;
	Handle hSiegeUnit;
	Handle hStarter;
	Handle hRcktPod;
	Handle hSubverted;	//###Version2.0

	Handle hScrPool;	//###Version2.0
	char szTmpPath1[16] = {"\0"};	//###Version2.0
	char szTmpPath2[16] = {"\0"};	//###Version2.0
	char szTmpPath3[16] = {"\0"};	//###Version2.0

	//int iStartGroup;
	int iAttackPathChoice;
	int iEQSound=0;
	int iX;
	int iY;
	int iS;
	int iN;
	int iCnt;			//###Version2.0
	int iPoolSelector;	//###Version2.0

	int *iLeadptrX;
	int *iLeadptrY;
	int *iLeadptrZ;
	int *iServiceptrX;
	int *iServiceptrY;
	int *iServiceptrZ;
	int *iSupportptrX;
	int *iSupportptrY;
	int *iSupportptrZ;
	int *iPatrolptrX;
	int *iPatrolptrY;
	int *iPatrolptrZ;
	int *iHumanptrX;
	int *iHumanptrZ;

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
	//initialize random numbers
	if (bImHosting && (!start_done) && (!bHostIsReady)) {
		time(&ltime);
		for (iX=0; iX<MAX_RDMNUMS; ++iX) {
			G66RandomNum[iX] = int(ltime % (int(GetRandomFloat(32768))));
		}
		//iCurrentRdmNum = 0;
		//for (iCnt=0;iCnt<MAX_SCRAPPOOLS;iCnt++) {
		//	iPoolSelector[iCnt] = GetNextRdmNum(0)%3;
		//}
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
		//Scion do not have a training center,
		//this simplifies condition checking for late-game AIP switch
		if (mySide==SIDE_SCION) have_train=true;
		else have_train=false;

		//###Version2.0
		if ((G66DifficultyLvl>CFG_NORMAL) && (mySide==SIDE_SCION)) bSubvertGrp = true;

		if (mySide==SIDE_SCION) { // Computer team is Scion
			enemy_reinforcement_time=enemy_reinforcement_time-iScionReinforcementAdj;
		}
		if (HumanSide==SIDE_SCION) {  //Human team is Scion
			friend_reinforcement_time=friend_reinforcement_time-iScionReinforcementAdj;
		}

		//###Version2.0
		// place scrap pools
		if (G66RdmScrapPools==CFG_ON) {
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
			}
		}
		else {
			//non-random scrap pools
			for (iCnt=0;iCnt<MAX_SCRAPPOOLS;iCnt++) {
				sprintf(szTmpPath1, "scrpool%da",(iCnt+1));
				sprintf(szTmpPath2, "scrpool%db",(iCnt+1));
				sprintf(szTmpPath3, "scrpool%dc",(iCnt+1));
				BuildObject(DefaultScrapPool,0,szTmpPath1);
				SprinkleScrap2(szTmpPath2,4);
				SprinkleScrap2(szTmpPath3,4);
			}
		}

		//###Version2.0
		// place jammers
		if (mySide==SIDE_SCION) {
			for (iCnt=1;iCnt<=MAX_JAMMERS;iCnt++) {
				sprintf(szTmpPath1, "jammer%d",iCnt);
				BuildObject("fbjamm",comp_team,szTmpPath1);
			}
		}

		//###Version2.0
		// place scrap fields
		if (G66RdmScrapFields==CFG_ON) {
			for (iCnt=1;iCnt<=MAX_SCRAPFLDS;iCnt++) {
				sprintf(szTmpPath1, "scrfield%d",iCnt);
				SprinkleScrap(szTmpPath1,3,3);
			}
		}
		else {
			//non-random scrap fields
			for (iCnt=1;iCnt<=MAX_SCRAPFLDS;iCnt++) {
				sprintf(szTmpPath1, "scrfield%d",iCnt);
				SprinkleScrap2(szTmpPath1,6);
			}
		}

		//###Version2.0
		// place mine fields
		if (G66CPUMineFields==CFG_ON) {
			for (iCnt=1;iCnt<=MAX_MINEFLDS;iCnt++) {
				sprintf(szTmpPath1,"minefld%d",iCnt);
				if (mySide==1) ScatterMines(szTmpPath1,2,2);
				else ScatterMines(szTmpPath1,3,3);
			}
		}

		//###Version2.0
		// place killer jak herds
		if (G66RdmFauna==CFG_ON) {
			for (iCnt=1;iCnt<=MAX_JAKHERDS;iCnt++) {
				sprintf(szTmpPath1, "jakherd%d",iCnt);
				ScatterJaks(szTmpPath1,3,0);
			}
		}

		//###Version2.0
		// place rhino herds
		if (G66RdmFauna==CFG_ON) {
			for (iCnt=1;iCnt<=MAX_RHINOHERDS;iCnt++) {
				sprintf(szTmpPath1, "rhinoherd%d",iCnt);
				ScatterRhinos(szTmpPath1,2,0);
			}
		}


		//PrintConsoleMessage("About to enter SetupExtraVehicles");
		SetupExtraVehicles();


		//int grp=GetFirstEmptyGroup();			
		//SetGroup(recycler,grp);

		//Human Team starting reinforcements
		if (HumanSide==SIDE_ISDF) {  //Human team is ISDF
			if (G66HTStartForce > CFG_LOW) {
				hStarter=BuildObject("ivturr66",strat_team,"Turret1");
				SetRandomHeadingAngle(hStarter);
				//iStartGroup=GetFirstEmptyGroup();
				SetGroup(hStarter,1);

				hStarter=BuildObject("ivturr66",strat_team,"Turret2");
				SetRandomHeadingAngle(hStarter);
				SetGroup(hStarter,1);

				//Place scavs near Turret2 - ###Patch1.3
				GetPosition(hStarter, vPosition);
				vPosition=GetPositionNear(vPosition, 20.0f, 25.0f);
				hStarter=BuildObject("ivscav66m", strat_team, vPosition);
				SetRandomHeadingAngle(hStarter);
				SetGroup(hStarter,6);
				if (G66HTStartForce > CFG_NORMAL) {
					vPosition=GetPositionNear(vPosition, 10.0f, 15.0f);
					hStarter=BuildObject("ivscav66m", strat_team, vPosition);
					SetRandomHeadingAngle(hStarter);
					SetGroup(hStarter,6);
				}

				hStarter=BuildObject("ivturr66",strat_team,"Turret3");
				SetRandomHeadingAngle(hStarter);
				SetGroup(hStarter,1);
			}
			if (G66HTStartForce > CFG_NORMAL) {
				hStarter=BuildObject("ivscout66",strat_team,"Scout1");
				SetRandomHeadingAngle(hStarter);
				//iStartGroup=iStartGroup+1;
				SetGroup(hStarter,2);

				hStarter=BuildObject("ivscout66",strat_team,"Scout2");
				SetRandomHeadingAngle(hStarter);
				SetGroup(hStarter,2);

				hStarter=BuildObject("ivscout66",strat_team,"Scout3");
				SetRandomHeadingAngle(hStarter);
				SetGroup(hStarter,2);

				//hStarter=BuildObject("ivtank66",strat_team,"Tank1");
				//iStartGroup=iStartGroup+1;			
				//SetGroup(hStarter,iStartGroup);
			
				//hStarter=BuildObject("ivtank66",strat_team,"Tank2");
				//SetGroup(hStarter,iStartGroup);
				
				//hStarter=BuildObject("ivtank66",strat_team,"Tank3");
				//SetGroup(hStarter,iStartGroup);
			}
		}
		else { //Human Team is Scion
			if (G66HTStartForce > CFG_LOW) {
				hStarter=BuildObject("fvturr66",strat_team,"Turret1");
				SetRandomHeadingAngle(hStarter);
				//iStartGroup=GetFirstEmptyGroup();
				SetGroup(hStarter,1);

				hStarter=BuildObject("fvturr66",strat_team,"Turret2");
				SetRandomHeadingAngle(hStarter);
				SetGroup(hStarter,1);

				//Place scavs near Turret2 - ###Patch1.3
				GetPosition(hStarter, vPosition);
				vPosition=GetPositionNear(vPosition, 20.0f, 25.0f);
				hStarter=BuildObject("fvscav66m", strat_team, vPosition);
				SetRandomHeadingAngle(hStarter);
				SetGroup(hStarter,6);
				if (G66HTStartForce > CFG_NORMAL) {
					vPosition=GetPositionNear(vPosition, 10.0f, 15.0f);
					hStarter=BuildObject("fvscav66m", strat_team, vPosition);
					SetRandomHeadingAngle(hStarter);
					SetGroup(hStarter,6);
				}

				hStarter=BuildObject("fvturr66",strat_team,"Turret3");
				SetRandomHeadingAngle(hStarter);
				SetGroup(hStarter,1);
			}
			if (G66HTStartForce > CFG_NORMAL) {
				hStarter=BuildObject("fvscout",strat_team,"Scout1");
				SetRandomHeadingAngle(hStarter);
				//iStartGroup=iStartGroup+1;
				SetGroup(hStarter,2);

				hStarter=BuildObject("fvscout",strat_team,"Scout2");
				SetRandomHeadingAngle(hStarter);
				SetGroup(hStarter,2);

				hStarter=BuildObject("fvscout",strat_team,"Scout3");
				SetRandomHeadingAngle(hStarter);
				SetGroup(hStarter,2);

				//hStarter=BuildObject("fvtank66",strat_team,"Tank1");
				//iStartGroup=iStartGroup+1;
				//SetGroup(hStarter,iStartGroup);
				
				//hStarter=BuildObject("fvtank66",strat_team,"Tank2");
				//SetGroup(hStarter,iStartGroup);
				
				//hStarter=BuildObject("fvtank66",strat_team,"Tank3");
				//SetGroup(hStarter,iStartGroup);
			}
		}

		//Computer Team starting reinforcements
		if (mySide==SIDE_SCION) { // Computer Team is Scion		
			if (G66CPUStartForce > CFG_LOW)
			{
				if (hRefTurret1 = BuildObject("fvturr66",comp_team,"gspir1")) {
                    Goto(hRefTurret1,"hold1");
				}
				
				if (hRefTurret2 = BuildObject("fvturr66",comp_team,"gspir2")) {
					Goto(hRefTurret2,"hold2");
				}
				
				if (hRefTurret3 = BuildObject("fvturr66",comp_team,"gspir3")) {
					Goto(hRefTurret3,"hold3");
				}

				//BuildObject("fvscout66p",comp_team,"ScoutEnemy1");
				//BuildObject("fvscout66p",comp_team,"ScoutEnemy2");
				BuildObject("fvsent66p",comp_team,"SentryEnemy1");
				BuildObject("fvsent66p",comp_team,"SentryEnemy2");
				//BuildObject("fvtank66p",comp_team,"TankEnemy1");
			}
			if (G66CPUStartForce > CFG_NORMAL)
			{
				//BuildObject("fvturr66",comp_team,"gspir4");
				if (hX = BuildObject("npscrx",0,"gspir4")) {
					GetPosition(hX, vPosition);
					vPosition=GetPositionNear(vPosition, 20.0f, 25.0f);
					hStarter=BuildObject("fvturr66", comp_team, vPosition);
					SetRandomHeadingAngle(hStarter);
					RemoveObject(hX);
				}

				//BuildObject("fvturr66",comp_team,"gspir5");
				if (hX = BuildObject("npscrx",0,"gspir5")) {
					GetPosition(hX, vPosition);
					vPosition=GetPositionNear(vPosition, 20.0f, 25.0f);
					hStarter=BuildObject("fvturr66", comp_team, vPosition);
					SetRandomHeadingAngle(hStarter);
					RemoveObject(hX);
				}

				if (G66DifficultyLvl>CFG_NORMAL) {
					//BuildObject("fvturr66",comp_team,"gspir6");
					if (hX = BuildObject("npscrx",0,"gspir6")) {
						GetPosition(hX, vPosition);
						vPosition=GetPositionNear(vPosition, 20.0f, 25.0f);
						hStarter=BuildObject("fvturr66", comp_team, vPosition);
						SetRandomHeadingAngle(hStarter);
						RemoveObject(hX);
					}
				}

				// BuildObject("fvscout66p",comp_team,"ScoutEnemy3");
				BuildObject("fvsent66p",comp_team,"SentryEnemy3");
				//BuildObject("fvtank66p",comp_team,"tankEnemy2");
				//BuildObject("fvtank66p",comp_team,"tankEnemy3");
			}
		}
		else {
			if (G66CPUStartForce > CFG_LOW)
			{
				if (hRefTurret1 = BuildObject("ivturr66",comp_team,"gtow1")) {
					Goto(hRefTurret1,"hold1");
				}

				if (hRefTurret2 = BuildObject("ivturr66",comp_team,"gtow2")) {
					Goto(hRefTurret2,"hold2");
				}

				if (hRefTurret3 = BuildObject("ivturr66",comp_team,"gtow3")) {
					Goto(hRefTurret3,"hold3");
				}

				//BuildObject("ivscout66p",comp_team,"ScoutEnemy1");
				//BuildObject("ivscout66p",comp_team,"ScoutEnemy2");
				BuildObject("ivmisl66p",comp_team,"SentryEnemy1");
				BuildObject("ivmisl66p",comp_team,"SentryEnemy2");
				//BuildObject("ivtank66p",comp_team,"TankEnemy1");
			}
			if (G66CPUStartForce > CFG_NORMAL)
			{
				//BuildObject("ivturr66",comp_team,"gtow4");
				if (hX = BuildObject("npscrx",0,"gtow4")) {
					GetPosition(hX, vPosition);
					vPosition=GetPositionNear(vPosition, 20.0f, 25.0f);
					hStarter=BuildObject("ivturr66", comp_team, vPosition);
					SetRandomHeadingAngle(hStarter);
					RemoveObject(hX);
				}

				//BuildObject("ivturr66",comp_team,"gtow5");
				if (hX = BuildObject("npscrx",0,"gtow5")) {
					GetPosition(hX, vPosition);
					vPosition=GetPositionNear(vPosition, 20.0f, 25.0f);
					hStarter=BuildObject("ivturr66", comp_team, vPosition);
					SetRandomHeadingAngle(hStarter);
					RemoveObject(hX);
				}

				if (G66DifficultyLvl>CFG_NORMAL) {
					//BuildObject("ivturr66",comp_team,"gtow6");
					if (hX = BuildObject("npscrx",0,"gtow6")) {
						GetPosition(hX, vPosition);
						vPosition=GetPositionNear(vPosition, 20.0f, 25.0f);
						hStarter=BuildObject("ivturr66", comp_team, vPosition);
						SetRandomHeadingAngle(hStarter);
						RemoveObject(hX);
					}
				}
				
				BuildObject("ivscout66p",comp_team,"ScoutEnemy3");
				BuildObject("ivmisl66p",comp_team,"SentryEnemy3");
				//BuildObject("ivtank66p",comp_team,"tankEnemy2");
				//BuildObject("ivtank66p",comp_team,"tankEnemy3");
			}
		}

		//Computer Team startup set pieces
		if (bSetPieces) {

			/*
			//@@@
			// (moved to aip switching for endgame and siege)
			if (mySide==SIDE_SCION) {
				if (G66DifficultyLvl>CFG_LOW) {
					if (hSetFury1=BuildObject("fvsav",comp_team,"Fury1")) {
						Patrol(hSetFury1,"Fury1");
					}
					if (hSetFury2=BuildObject("fvsav",comp_team,"Fury2")) {
						Patrol(hSetFury2,"Fury2");
					}
				}
				if (G66DifficultyLvl>CFG_NORMAL) {
					if (hSetFury3=BuildObject("fvsav",comp_team,"Fury3")) {
						Patrol(hSetFury3,"Fury3");
					}
					if (hSetFury4=BuildObject("fvsav",comp_team,"Fury4")) {
						Patrol(hSetFury4,"Fury4");
					}
				}
			}
			*/

			if (mySide==SIDE_SCION) {
				if (G66DifficultyLvl>CFG_LOW) {
					if (hSetFuryTank1=BuildObject("xvsat66",comp_team,"FuryTank1")) {
						Patrol(hSetFuryTank1,"FuryTank1");
					}
					if (hSetFuryTank2=BuildObject("xvsat66",comp_team,"FuryTank2")) {
						Patrol(hSetFuryTank2,"FuryTank2");
					}
					if (hSetFuryTank3=BuildObject("xvsat66",comp_team,"FuryTank3")) {
						Patrol(hSetFuryTank3,"FuryTank3");
					}
					if (hSetFuryTank4=BuildObject("xvsat66",comp_team,"FuryTank4")) {
						Patrol(hSetFuryTank4,"FuryTank4");
					}
				}
				if (G66DifficultyLvl>CFG_NORMAL) {
					if (hSetFuryTank5=BuildObject("xvsat66",comp_team,"FuryTank5")) {
						Patrol(hSetFuryTank5,"FuryTank5");
					}
					if (hSetFuryTank6=BuildObject("xvsat66",comp_team,"FuryTank6")) {
						Patrol(hSetFuryTank6,"FuryTank6");
					}
				}
			}
			else {
				if (G66DifficultyLvl>CFG_LOW) {
					if (hSetFuryTank1=BuildObject("ivlsrpd66d",comp_team,"laserpod1b")) {
						Patrol(hSetFuryTank1,"FuryTank1");
					}
					if (hSetFuryTank1=BuildObject("ivlsrpd66d",comp_team,"laserpod1a")) {
						Patrol(hSetFuryTank1,"FuryTank1");
					}
					if (hSetFuryTank2=BuildObject("ivlsrpd66d",comp_team,"laserpod2b")) {
						Patrol(hSetFuryTank2,"FuryTank2");
					}
					if (hSetFuryTank2=BuildObject("ivlsrpd66d",comp_team,"laserpod2a")) {
						Patrol(hSetFuryTank2,"FuryTank2");
					}
					if (hSetFuryTank3=BuildObject("ivlsrpd66d",comp_team,"laserpod3b")) {
						Patrol(hSetFuryTank3,"FuryTank3");
					}
					if (hSetFuryTank3=BuildObject("ivlsrpd66d",comp_team,"laserpod3a")) {
						Patrol(hSetFuryTank3,"FuryTank3");
					}
					if (hSetFuryTank4=BuildObject("ivlsrpd66d",comp_team,"laserpod4b")) {
						Patrol(hSetFuryTank4,"FuryTank4");
					}
					if (hSetFuryTank4=BuildObject("ivlsrpd66d",comp_team,"laserpod4a")) {
						Patrol(hSetFuryTank4,"FuryTank4");
					}
				}
				if (G66DifficultyLvl>CFG_NORMAL) {
					if (hSetFuryTank5=BuildObject("ivlsrpd66d",comp_team,"laserpod5b")) {
						Patrol(hSetFuryTank5,"FuryTank5");
					}
					if (hSetFuryTank5=BuildObject("ivlsrpd66d",comp_team,"laserpod5a")) {
						Patrol(hSetFuryTank5,"FuryTank5");
					}
					if (hSetFuryTank6=BuildObject("ivlsrpd66d",comp_team,"laserpod6b")) {
						Patrol(hSetFuryTank6,"FuryTank6");
					}
					if (hSetFuryTank6=BuildObject("ivlsrpd66d",comp_team,"laserpod6a")) {
						Patrol(hSetFuryTank6,"FuryTank6");
					}
				}
			}

			if (mySide==SIDE_SCION) { // Computer Team is Scion
				BuildObject("fbrspir66sp",comp_team,"RcktTwr1");
				BuildObject("fbrspir66sp",comp_team,"RcktTwr2");
				if (G66DifficultyLvl>CFG_LOW) {
					BuildObject("fbrspir66sp",comp_team,"RcktTwr3");
					BuildObject("fbrspir66sp",comp_team,"RcktTwr4");
				}
				if (G66DifficultyLvl>CFG_NORMAL) {
					BuildObject("fbrspir66sp",comp_team,"RcktTwr5");
					BuildObject("fbrspir66sp",comp_team,"RcktTwr6");
				}
			}
			else { //Computer Team is ISDF
				BuildObject("ibpgup66m",comp_team,"PwrGen1");
				//if (G66DifficultyLvl>CFG_LOW) {
				//	BuildObject("ibpgen",comp_team,"PwrGen2");
				//}

				BuildObject("ibrtow2sp",comp_team,"RcktTwr1");
				BuildObject("ibrtow2sp",comp_team,"RcktTwr2");
				if (G66DifficultyLvl>CFG_LOW) {
					BuildObject("ibrtow2sp",comp_team,"RcktTwr3");
					BuildObject("ibrtow2sp",comp_team,"RcktTwr4");
				}
				if (G66DifficultyLvl>CFG_NORMAL) {
					BuildObject("ibrtow2sp",comp_team,"RcktTwr5");
					BuildObject("ibrtow2sp",comp_team,"RcktTwr6");
				}
			}
		}

		/////////////////////////////
		//Set up the computer team
		/////////////////////////////
		if (mySide==SIDE_SCION) { // Computer Team is Scion
			//recycler=BuildObject("ivrecy",strat_team,"Recycler");
			enemy_recycler=BuildObject("fvrecy_m66c",comp_team,"RecyclerEnemy");	//###Version2.0
			TeamIsSetUp[comp_team]=true;
			RecyclerHandles[comp_team]=enemy_recycler;

			BuildObject("fvturr66",comp_team,"turretEnemy1");
			BuildObject("fvturr66",comp_team,"turretEnemy2");
			BuildObject("fvturr66",comp_team,"turretEnemy3");
			BuildObject("fvturr66",comp_team,"turretEnemy4");
			BuildObject("fvturr66",comp_team,"turretEnemy5");
			BuildObject("fvturr66",comp_team,"turretEnemy6");
			BuildObject("fvturr66",comp_team,"turretEnemy7");
			BuildObject("fvturr66",comp_team,"turretEnemy8");
		}
		else { //Computer Team is ISDF
			//recycler=BuildObject("fvrecy",strat_team,"Recycler");
			enemy_recycler=BuildObject("ivrecy_m66c",comp_team,"RecyclerEnemy");	//###Version2.0
			TeamIsSetUp[comp_team]=true;
			RecyclerHandles[comp_team]=enemy_recycler;

			BuildObject("ivturr66",comp_team,"turretEnemy1");
			BuildObject("ivturr66",comp_team,"turretEnemy2");
			BuildObject("ivturr66",comp_team,"turretEnemy3");
			BuildObject("ivturr66",comp_team,"turretEnemy4");
			BuildObject("ivturr66",comp_team,"turretEnemy5");
			BuildObject("ivturr66",comp_team,"turretEnemy6");
			BuildObject("ivturr66",comp_team,"turretEnemy7");
			BuildObject("ivturr66",comp_team,"turretEnemy8");
		}
		
		int grp=GetFirstEmptyGroup();			
		SetGroup(recycler,grp);
		/*
		if (myGoal==0)
		{
			// check my team..
			if (HumanSide==SIDE_ISDF) {
				SetPlan("isdfteam.aip",strat_team);
			}
			else
			{
				SetPlan("scionteam.aip",strat_team);
			}	
		}
		*/

		SetCPUAIPlan(mySide,HumanSide,AIPType0);

		// do enemies
		//	ClearObjectives();
		//	AddObjective("isdf0501.otf",WHITE,5.0f);

		//if (mySide==SIDE_SCION) // CPU is Scion
		//	BuildObject("fvscav",comp_team,"ScavengerEnemy");
		//else
		//	BuildObject("ivscav",comp_team,"ScavengerEnemy");

		// power ups?
		/*
		BuildObject("apammo",0,"ammo1");
		BuildObject("apammo",0,"ammo2");
		BuildObject("apammo",0,"ammo3");
		BuildObject("aprepa",0,"repair1");
		BuildObject("aprepa",0,"repair2");
		BuildObject("aprepa",0,"repair3");
		*/
		
		// objectives .. later make this optional	
		//	CreateObjectives();

		SetScrap(comp_team,60);
		SetScrap(1,40);

		CalcCliffs("attack1");		//###Patch1.3
		CalcCliffs("attack2");		//###Patch1.3
		CalcCliffs("attack3");		//###Patch1.3
		CalcCliffs("mbtattack");	//###Patch1.3
		CalcCliffs("patrol1");		//###Patch1.3
		CalcCliffs("patrol2");		//###Patch1.3
		CalcCliffs("patrol3");		//###Patch1.3

		start_done=true;  //now we are really done
	}
	///////////////////////////
	// END OF STARTING SETUP
	///////////////////////////

	if (start_done) {
	if (time_count%enemy_reinforcement_time==0)
	{
		//AddToMessagesBox("Building Enemy Reinforcements!");
	#if defined	LOGFILE
		TIMEPRINT;
		TRACE(" - Building Computer Team reinforcements\n");
	#endif

		if (bSetPieces) {
			if (mySide==SIDE_SCION) {
				if (G66DifficultyLvl>CFG_LOW) {
					if (!IsAround(hSetFuryTank1))  {
						if (hSetFuryTank1=BuildObject("xvsat66",comp_team,"FuryTank1")) {
							Patrol(hSetFuryTank1,"FuryTank1");
						}
					}
					if (!IsAround(hSetFuryTank2))  {
						if (hSetFuryTank2=BuildObject("xvsat66",comp_team,"FuryTank2")) {
							Patrol(hSetFuryTank2,"FuryTank2");
						}
					}
					if (!IsAround(hSetFuryTank3))  {
						if (hSetFuryTank3=BuildObject("xvsat66",comp_team,"FuryTank3")) {
							Patrol(hSetFuryTank3,"FuryTank3");
						}
					}
					if (!IsAround(hSetFuryTank4))  {
						if (hSetFuryTank4=BuildObject("xvsat66",comp_team,"FuryTank4")) {
							Patrol(hSetFuryTank4,"FuryTank4");
						}
					}
				}
				if (G66DifficultyLvl>CFG_NORMAL) {
					if (!IsAround(hSetFuryTank5))  {
						if (hSetFuryTank5=BuildObject("xvsat66",comp_team,"FuryTank5")) {
							Patrol(hSetFuryTank5,"FuryTank5");
						}
					}
					if (!IsAround(hSetFuryTank6))  {
						if (hSetFuryTank4=BuildObject("xvsat66",comp_team,"FuryTank6")) {
							Patrol(hSetFuryTank6,"FuryTank6");
						}
					}
				}
			}
			else {
				if (G66DifficultyLvl>CFG_LOW) {
					if (!IsAround(hSetFuryTank1))  {
						if (hSetFuryTank1=BuildObject("ivlsrpd66d",comp_team,"laserpod1a")) {
							Patrol(hSetFuryTank1,"FuryTank1");
						}
					}
					if (!IsAround(hSetFuryTank2))  {
						if (hSetFuryTank2=BuildObject("ivlsrpd66d",comp_team,"laserpod2a")) {
							Patrol(hSetFuryTank2,"FuryTank2");
						}
					}
					if (!IsAround(hSetFuryTank3))  {
						if (hSetFuryTank3=BuildObject("ivlsrpd66d",comp_team,"laserpod3a")) {
							Patrol(hSetFuryTank3,"FuryTank3");
						}
					}
					if (!IsAround(hSetFuryTank4))  {
						if (hSetFuryTank4=BuildObject("ivlsrpd66d",comp_team,"laserpod4a")) {
							Patrol(hSetFuryTank4,"FuryTank4");
						}
					}
				}
				if (G66DifficultyLvl>CFG_NORMAL) {
					if (!IsAround(hSetFuryTank5))  {
						if (hSetFuryTank3=BuildObject("ivlsrpd66d",comp_team,"laserpod5a")) {
							Patrol(hSetFuryTank5,"FuryTank5");
						}
					}
					if (!IsAround(hSetFuryTank6))  {
						if (hSetFuryTank6=BuildObject("ivlsrpd66d",comp_team,"laserpod6a")) {
							Patrol(hSetFuryTank6,"FuryTank6");
						}
					}
				}
			}

			/*
			//@@@
			// (moved to aip switching for endgame and siege)
			if (mySide==SIDE_SCION) {
				if (G66DifficultyLvl>CFG_LOW) {
					if (!IsAround(hSetFury1)) {
						if (hSetFury1=BuildObject("fvsav",comp_team,"Fury1")) {
							Patrol(hSetFury1,"Fury1");
						}
					}
					if (!IsAround(hSetFury2)) {
						if (hSetFury2=BuildObject("fvsav",comp_team,"Fury2")) {
							Patrol(hSetFury2,"Fury2");
						}
					}
				}
				if (G66DifficultyLvl>CFG_NORMAL) {
					if (!IsAround(hSetFury3)) {
						if (hSetFury3=BuildObject("fvsav",comp_team,"Fury3")) {
							Patrol(hSetFury3,"Fury3");
						}
					}
					if (!IsAround(hSetFury4)) {
						if (hSetFury4=BuildObject("fvsav",comp_team,"Fury4")) {
							Patrol(hSetFury4,"Fury4");
						}
					}
				}
			}
			*/
		}
		
		if (mySide==SIDE_SCION) { // Computer Team is Scion
			//release wandering rocket pods
		#if defined	LOGFILE
			TIMEPRINT;
			TRACE(" - Dispatching Rocket Pods and Other Reinforcements \n");
			LogOdfName(h);
		#endif
			if (hRcktPod=BuildObject("fvrpod",comp_team,"hold1")) {
				Goto(hRcktPod,"attack1");
			}
			if (hRcktPod=BuildObject("fvrpod",comp_team,"hold2")) {
				Goto(hRcktPod,"attack2");
			}
			if (hRcktPod=BuildObject("fvrpod",comp_team,"hold3")) {
				Goto(hRcktPod,"attack3");	//###Version2.0
			}

			if (G66CPUStartForce > CFG_LOW) {
				if (!IsAround(hRefTurret1)) {
					if (hRefTurret1=BuildObject("fvturr66",comp_team,"build1")) {
						Goto(hRefTurret1,"hold1");
					}
				}

				if (!IsAround(hRefTurret2)) {
					if (hRefTurret2=BuildObject("fvturr66",comp_team,"build2")) {
						Goto(hRefTurret2,"hold2");
					}
				}

				//BuildObject("fvscout66p",comp_team,"ScoutEnemy1");
				//BuildObject("fvscout66p",comp_team,"ScoutEnemy2");
				BuildObject("fvsent66p",comp_team,"SentryEnemy1");
				BuildObject("fvsent66p",comp_team,"SentryEnemy2");
				//BuildObject("fvtank66p",comp_team,"TankEnemy1");
				//BuildObject("fvtank66p",comp_team,"TankEnemy2");
			}

			if (G66CPUStartForce > CFG_NORMAL) {
				if (!IsAround(hRefTurret3)) {
					if (hRefTurret3=BuildObject("fvturr66",comp_team,"build1")) {
						Goto(hRefTurret3,"hold3");
					}
				}

				//BuildObject("fvscout66p",comp_team,"ScoutEnemy3");
				BuildObject("fvsent66p",comp_team,"SentryEnemy3");
				//BuildObject("fvtank66p",comp_team,"TankEnemy3");

				AddScrap(comp_team,10);
			}
		}
		else { // Computer Team is ISDF
			//###Version2.0
		#if defined	LOGFILE
			TIMEPRINT;
			TRACE(" - Dispatching Interceptors and Other Reinforcements \n");
			LogOdfName(h);
		#endif
			hTarget = SelectTarget(GET_BASE);
			if (hAttacker=BuildObject("ivintc",comp_team,"Interceptor1")) {
				Attack(hAttacker,hTarget);
			}
			if (hAttacker=BuildObject("ivintc",comp_team,"Interceptor2")) {
				Attack(hAttacker,hTarget);
			}
			if (hAttacker=BuildObject("ivintc",comp_team,"Interceptor3")) {
				Attack(hAttacker,hTarget);
			}

			if (G66CPUStartForce > CFG_LOW) {
				if (!IsAround(hRefTurret1)) {
					if (hRefTurret1=BuildObject("ivturr66",comp_team,"build1")) {
						Goto(hRefTurret1,"hold1");
					}
				}

				if (!IsAround(hRefTurret2)) {
					if (hRefTurret2=BuildObject("ivturr66",comp_team,"build2")) {
						Goto(hRefTurret2,"hold2");
					}
				}
				
				//BuildObject("ivscout66p",comp_team,"ScoutEnemy1");
				//BuildObject("ivscout66p",comp_team,"ScoutEnemy2");
				BuildObject("ivmisl66p",comp_team,"SentryEnemy1");
				BuildObject("ivmisl66p",comp_team,"SentryEnemy2");
				//BuildObject("ivtank66p",comp_team,"TankEnemy1");
				//BuildObject("ivtank66p",comp_team,"TankEnemy2");
			}

			if (G66CPUStartForce > CFG_NORMAL) {
				if (!IsAround(hRefTurret3)) {
					if (hRefTurret3=BuildObject("ivturr66",comp_team,"build1")) {
						Goto(hRefTurret3,"hold3");
					}
				}

				//BuildObject("ivscout66p",comp_team,"ScoutEnemy3");
				BuildObject("ivmisl66p",comp_team,"SentryEnemy3");
				//BuildObject("ivtank66p",comp_team,"TankEnemy3");
				
				AddScrap(comp_team,10);
			}
		}
	}

	// count human players
	if ((time_count%101)==0) { // Evaluate this every 10.1 seconds
		NumHumans=CountPlayers();
	}

	/////////////////////////////////
	//look for subversion by Scion
	/////////////////////////////////
	if (bSubvertGrp && (mySide==1)) {
		if ((time_count%13)==0) { // Evaluate this every 1.3 seconds
			if (IsAround(hSubverter)) {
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
							*iHumanptrX++=NULL;  //unit id
							*iHumanptrX++=0;  //number kills
							*iHumanptrX=0;    //skill level
							bFoundIt=true;
						}
					}
				}

				if (bFoundIt) {
					bSkipIt = false;
					if ((IsOdfFormat(hSubverted,"ibgtow",GET_CFG))
						|| (IsOdfFormat(hSubverted,"ibgtow66m",GET_CFG))
						|| (IsOdfFormat(hSubverted,"fbspir",GET_CFG))) {
						if ((GetNextRdmNum(0)%4)>0) {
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
						&& (!IsOdfFormat(hSubverted,"fbspir",GET_CFG))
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
		}
	}
	//end of subversion check

	///////////////////////////////////////////////////////////
	//look for subversion by Scion (multi-subverter version)
	///////////////////////////////////////////////////////////
	/*
	if (bSubvertGrp && (mySide==SIDE_SCION) && (iSubvertCnt>0)) 
	{
		if ((time_count%13)==0) { // Evaluate this every 1.3 seconds
			for (iX=0; iX<MAX_SUBVERT_UNITS; ++iX) 
			{
				if (*(iSubvertptr+iX)==NULL) 
				{
					break;
				}
				else if (IsAround(*(iSubvertptr+iX))) 
				{
					bFoundIt=false;
					//look for the victim
					for (iX=0; iX<MAX_HUMAN_UNITS; ++iX) 
					{
						iHumanptrX = *(iHumanptr+iX);
						//look for the last unit
						if (*iHumanptrX==NULL) {
							if (bFoundIt) {
								//fill the slot vacated by the subverted unit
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
						//look for the victim
						else if ((GetWhoShotMe(*iHumanptrX))==(*(iSubvertptr+iX))) 
						{
							if (IsPlayer(*iHumanptrX)) {
								break;
							}
							else {
								//remove victim from human unit array
								hSubverted = *iHumanptrX;
								iHumanptrZ = iHumanptrX;
								*iHumanptrX++ = NULL;  //unit id
								*iHumanptrX++ = NULL;  //number kills
								*iHumanptrX = NULL;    //skill level
								bFoundIt = true;
							
							#if defined	LOGFILE
								TIMEPRINT;
								TRACE(" - Unit Subverted \n");
								LogOdfName(hSubverted);
								TRACE(" - Subversion unit name follows: \n");
								LogOdfName(*(iSubvertptr+iX));
							#endif
							}
						}
					}

					if (bFoundIt) {
						//gun towers
						if ((IsOdfFormat(hSubverted,"ibgtow",GET_CFG))
							|| (IsOdfFormat(hSubverted,"fbspir",GET_CFG))) {
							if ((GetCurHealth(hSubverted))<((GetMaxHealth(hSubverted))/2)) {
								SetTeamNum(hSubverted,comp_team);
								SetCurHealth(hSubverted, (GetMaxHealth(hSubverted)/2));
								SetCurAmmo(hSubverted, (GetMaxAmmo(hSubverted)/2));
							#if defined	LOGFILE
								TIMEPRINT;
								TRACE(" - Gun Tower or Spire Subversion Complete \n");
							#endif
							}
						}
						else {
							//assault tanks and walkers
							//put these in the subverter array, give subversion weapon
							if ((IsOdfTypeFormat(hSubverted,"vatank",GET_CFG))
								|| (IsOdfTypeFormat(hSubverted,"vwalk",GET_CFG))) {
								if ((GetCurHealth(hSubverted))<((GetMaxHealth(hSubverted))/2)) {
									for (iS=0; iS<MAX_SUBVERT_UNITS; ++iS) {
										if (*(iSubvertptr+iS)==NULL) {
											*(iSubvertptr+iS)=hSubverted;
											iSubvertCnt++;
											GiveWeapon(hSubverted,"gsubvert_c");
										#if defined	LOGFILE
											TIMEPRINT;
											TRACE(" - Assault Unit Converted to Subverter \n");
										#endif
											break;
										}
									}
									SetTeamNum(hSubverted,comp_team);
									SetCurHealth(hSubverted, (GetMaxHealth(hSubverted)/2));
									SetCurAmmo(hSubverted, (GetMaxAmmo(hSubverted)/2));
								#if defined	LOGFILE
									TIMEPRINT;
									TRACE(" - Assault Unit Subversion Complete \n");
								#endif
								}
								//send subverted unit to attack
								if (hNearestEnemy=GetNearestEnemy(hSubverted)) {
									Attack(hSubverted,hNearestEnemy);
								}
								else {
									hTarget = SelectTarget(GET_ANY);
									Attack(hSubverted,hTarget);
								}
							}
							//other craft
							else { 
								SetTeamNum(hSubverted,comp_team);
								SetCurHealth(hSubverted, (GetMaxHealth(hSubverted)));
								SetCurAmmo(hSubverted, (GetMaxAmmo(hSubverted)));
							#if defined	LOGFILE
								TIMEPRINT;
								TRACE(" - Unit Subversion Complete \n");
							#endif

								//if it's not a turret, defend subverter
								if (!IsOdfTypeFormat(hSubverted,"vturr",GET_CFG)) {
									Defend2(hSubverted,(*(iSubvertptr+iX)));
									for (iS=0; iS<MAX_SURPLUS_UNITS; ++iS) {
										if (*(iSurplusptr+iS)==NULL) {
											*(iSurplusptr+iS)=hSubverted;
											break;
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}*/
	//end of subversion check

	//###Version2.0
	////////////////////////////////////////
	// break assault groups at human base
	////////////////////////////////////////
	if ((time_count%31)==0) {  //evaluate every 3.1 seconds
		for (iX=0; iX<MAX_LEAD_UNITS; ++iX) {
			iLeadptrX = *(iLeadptr + iX);
			if (*iLeadptrX==NULL) {
				break;
			}
			if (GetDistance(*iLeadptrX, recycler)<(301+(50*G66DifficultyLvl))) {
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

	//move new leaders to the assembly point
	if ((time_count%67)==0) {  //evaluate every 6.7 seconds
		for (iX=0; iX<MAX_LEAD_UNITS; ++iX) {
			iLeadptrX = *(iLeadptr + iX);
			iLeadptrY = iLeadptrX + 1;
			if (*iLeadptrX==NULL) {
				break;
			}
			else if ((*iLeadptrY==NULL)
				|| (*iLeadptrY==0)) {
				if (IsAround(*iLeadptrX)) {
					//leader is holding, ready to move
					*iLeadptrY=1;
					if ((GetNextRdmNum(iX)%2)==0) {
						Goto(*iLeadptrX,"hold1");
					}
					else {
						Goto(*iLeadptrX,"hold2");
					}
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
					//if ((IsOdfFormat(*iSupportptrX,"fvwalk66s",GET_NAME)) 
					//	|| (IsOdfFormat(*iSupportptrX,"ivrckt66s",GET_NAME))) {
						Goto(*iSupportptrX,"asmbl1");
					}
					else {
						Patrol(*iSupportptrX,"patrol1");
					}
				}
			}
		}
	}

	//dispatch assault groups by leader
	if ((time_count%iLeaderInterval)==0) { 
		for (iX=0; iX<MAX_LEAD_UNITS; ++iX) {
			iLeadptrX = *(iLeadptr+iX);
			iLeadptrY = iLeadptrX + 1;
			if (*iLeadptrX==NULL) {
				break;
			}
			else if (*iLeadptrY==1) {
				if (IsAround(*iLeadptrX)) {
					//leader is attacking
					*iLeadptrY = 2;

					//###Version2.0
					//add service units
					if (have_service) {
						if ((IsOdfFormat(*iLeadptrX,"ivwalk",GET_CFG))
							|| (IsOdfTypeFormat(*iLeadptrX,"vatank",GET_CFG))
							|| (IsOdfFormat(*iLeadptrX,"xvsat66x",GET_NAME))) { 
						//if ((IsOdfFormat(*iLeadptrX,"ivwalk66a", GET_NAME))
						//	|| (IsOdfTypeFormat(*iLeadptrX,"vatank66a", GET_NAME))
						//	|| (IsOdfFormat(*iLeadptrX,"ivstank66x", GET_NAME))
						//	|| (IsOdfFormat(*iLeadptrX,"fvatank66x", GET_NAME))
							//|| (IsOdfTypeFormat(*iLeadptrX,"vsat", GET_CFG))) { 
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
					//if (IsOdfTypeFormat(*iLeadptrX,"vtank66a",GET_NAME)) {
						if ((G66DifficultyLvl>CFG_LOW) && ((GetNextRdmNum(iX+1)%3)>0)) {
							AssignSupportUnit(*iLeadptrX);
						}
					}
					else if ((IsOdfFormat(*iLeadptrX,"xvsat66x",GET_NAME)) 
						|| (IsOdfTypeFormat(*iLeadptrX,"vatank",GET_CFG))) {
					//else if ((IsOdfTypeFormat(*iLeadptrX,"vsat",GET_CFG)) 
					//	|| (IsOdfFormat(*iLeadptrX,"fvatank66x",GET_NAME))
					//	|| (IsOdfFormat(*iLeadptrX,"ivstank66x",GET_NAME))) {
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
						//if (IsOdfTypeFormat(*iLeadptrX,"vtank66a",GET_NAME)) {
							iAttackPathChoice = GetNextRdmNum(iX+3)%9;
						}
						else {
							iAttackPathChoice = GetNextRdmNum(iX+3)%3;
						}

					#if defined	LOGFILE
						TIMEPRINT;
						TRACE1(" - time_count: %d\n", time_count);
						TRACE1(" - Leader Attack Path: %d\n", iAttackPathChoice+1);
						LogOdfName(*iLeadptrX);
					#endif

						switch (iAttackPathChoice) {
						case 0:
							Goto(*iLeadptrX,"attack1");
							//AddToMessagesBox("Leader Going to Attack1");
							break;
						case 1:
							Goto(*iLeadptrX,"attack2");
							//AddToMessagesBox("Leader Going to Attack2");
							break;
						case 2:
							Goto(*iLeadptrX,"attack3");
							//AddToMessagesBox("Leader Going to Attack3");
							break;
						default:
							Goto(*iLeadptrX,"mbtattack");
							//AddToMessagesBox("Leader Going to MBTAttack");
							break;
						}
					}
				}
			}
		}

		//dispatch remaining support units
		DispatchSupportUnits(GET_ANY);
	}

	//dispatch patrol units
	if ((time_count%iPatrolInterval)==0) 
	{ 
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
					if (siege_on || endgame) 
					{
						Patrol(*iPatrolptrX,"patrol1");
						//AddToMessagesBox("Sending unit to Patrol1");
						*iPatrolptrY=1;
					}
					else
					{
						iAttackPathChoice = GetNextRdmNum(iX)%3;

					#if defined	LOGFILE
						TIMEPRINT;
						TRACE(" - Dispatching Patrol Unit \n");
						LogOdfName(*iPatrolptrX);
					#endif

						switch (iAttackPathChoice) 
						{
						case 0:
							Patrol(*iPatrolptrX,"patrol1");
							//AddToMessagesBox("Sending unit to Patrol1");
							*iPatrolptrY=1;
							break;
						case 1:
							Patrol(*iPatrolptrX,"patrol2");
							//AddToMessagesBox("Sending unit to Patrol2");
							*iPatrolptrY=2;
							break;
						default:
							Patrol(*iPatrolptrX,"patrol3");
							//AddToMessagesBox("Sending unit to Patrol3");
							*iPatrolptrY=3;
							break;
						}
					}
				}
			}
		}
	}

	//switch patrol routes
	if ((time_count%PATROL_SWITCH)==0) 
	{ 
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
				if ((*iPatrolptrY!=0) && (*iPatrolptrY!=9)) 
				{
					iAttackPathChoice = GetNextRdmNum(iX)%5;
					if (iAttackPathChoice == *iPatrolptrY) 
					{
						iAttackPathChoice++;
						if (iAttackPathChoice > 3) iAttackPathChoice = 1;
					}

				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Switching Patrol Unit \n");
					LogOdfName(*iPatrolptrX);
				#endif

					switch (iAttackPathChoice) 
					{
					case 0:
						Patrol(*iPatrolptrX,"patrol1");
						//AddToMessagesBox("Sending unit to Patrol1");
						*iPatrolptrY=1;
						break;
					case 1:
						Patrol(*iPatrolptrX,"patrol2");
						//AddToMessagesBox("Sending unit to Patrol2");
						*iPatrolptrY=2;
						break;
					case 2:
						Patrol(*iPatrolptrX,"patrol3");
						//AddToMessagesBox("Sending unit to Patrol3");
						*iPatrolptrY=3;
						break;
					default:
						hTarget = SelectTarget(GET_EXTR);
						Attack(*iPatrolptrX,hTarget);
						// the unit is attacking
						*iPatrolptrY=9;
					}
				}
			}
		}
	}

	//dispatch surplus units
	//###Version2.0 revision
	if ((time_count%iSurplusInterval)==0) { 
		if (siege_on) {
			for (iX=0; iX<MAX_SURPLUS_UNITS; ++iX) {
				if (*(iSurplusptr+iX)==NULL) {
					break;
				}
				else if (IsAround(*(iSurplusptr+iX))) {
					if (hNearestEnemy=GetNearestEnemy(*(iSurplusptr+iX))) {
						Attack(*(iSurplusptr+iX), hNearestEnemy);
					}
					else {
						Patrol(*(iSurplusptr+iX),"patrol1");
					}
				}
			}
		}
		else {
			DispatchSurplusUnits(GET_ANY);
		}
	}

	//dispatch idle service units
	if ((time_count%iServiceInterval)==0) { 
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
	//dispatch surprise units
	if (G66DifficultyLvl>CFG_LOW) {
		if ((time_count%iSurpriseInterval)==0) { 
		#if defined	LOGFILE
			TIMEPRINT;
			TRACE(" - Surprise Attack!\n");
		#endif

			char AttackerODF[16];
			memset(AttackerODF,0,sizeof(AttackerODF)); 

			char PathPoint[16];
			memset(PathPoint,0,sizeof(PathPoint)); 

			switch (GetNextRdmNum(0)%7) {
			case 0:
				if (mySide==SIDE_SCION) strcpy(AttackerODF,"fvtank66");
				else strcpy(AttackerODF,"ivtank66");
				break;
			case 1:
				if (mySide==SIDE_SCION) strcpy(AttackerODF,"fvwalk");
				else strcpy(AttackerODF,"ivintc");
				break;
			case 2:
				if (mySide==SIDE_SCION) strcpy(AttackerODF,"fvltank66m");
				else strcpy(AttackerODF,"ivltank66m");
				break;
			default:
				if (mySide==SIDE_SCION) strcpy(AttackerODF,"fvtank66");
				else strcpy(AttackerODF,"ivtank66");
				break;
			}

			switch (GetNextRdmNum(1)%7) {
			case 0:
				strcpy(PathPoint,"surprise1");
				break;
			case 1:
				strcpy(PathPoint,"surprise2");
				break;
			case 2:
				strcpy(PathPoint,"surprise3");
				break;
			default:
				strcpy(PathPoint,"surprise3");
				break;
			}

			hTarget = SelectTarget(GET_BASE);
		#if defined	LOGFILE
			TIMEPRINT;
			TRACE(" - Surprise Attack Target: \n");
			LogOdfName(hTarget);
		#endif
			for (iX=0; iX<(2+NumHumans); ++iX) {
				if (hAttacker=BuildObject(AttackerODF,comp_team,PathPoint)) {
					Attack(hAttacker,hTarget);
				}
			}

			iSurpriseInterval = time_count + BASE_SURPRISE_INT + (GetNextRdmNum(2)%SURPRISE_INT_STEP);
		}
	}
	
	//###Version2.0
	//dispatch contradiction units
	if ((G66DifficultyLvl>CFG_LOW) && (siege_on || anti_assault || endgame)) {
		if ((time_count%iContraInterval)==0) { 
		#if defined	LOGFILE
			TIMEPRINT;
			TRACE(" - Contradiction Attack\n");
		#endif
			for (iX=0; iX<MAX_HUMAN_UNITS; ++iX) {
				iHumanptrX = *(iHumanptr + iX);
				if ((*iHumanptrX==NULL) || (iX>=(assault_counter-iAAThreshold+2))) {
					break;
				}
				if (IsAround(*iHumanptrX)) {
					if ((IsOdfTypeFormat(*iHumanptrX,"vwalk",GET_CFG)) 
						|| (IsOdfTypeFormat(*iHumanptrX,"vatank",GET_CFG))
						|| (IsOdfFormat(*iHumanptrX,"ivrckt",GET_CFG))) {
						if (mySide==SIDE_SCION) {
							for (iY=0; iY<G66DifficultyLvl; ++iY) {
								switch (GetNextRdmNum(iX)%3) {
								case 0:
									if (hAttacker=BuildObject("fvwalk",comp_team,"surprise1")) {
										Attack(hAttacker,*iHumanptrX);
										AddSurplusUnit(hAttacker);
									}
									break;
								case 1:
									if (hAttacker=BuildObject("fvtank66",comp_team,"surprise2")) {
										Attack(hAttacker,*iHumanptrX);
										AddSurplusUnit(hAttacker);
									}
									break;
								default:
									if (hAttacker=BuildObject("fvtank66",comp_team,"surprise3")) {
										Attack(hAttacker,*iHumanptrX);
										AddSurplusUnit(hAttacker);
									}
									break;
								}
							}
						}
						else {
							for (iY=0; iY<G66DifficultyLvl; ++iY) {
								switch (GetNextRdmNum(iY)%3) {
								case 0:
									if (hAttacker=BuildObject("ivintc",comp_team,"surprise1")) {
										Attack(hAttacker,*iHumanptrX);
										AddSurplusUnit(hAttacker);
									}
									break;
								case 1:
									if (hAttacker=BuildObject("ivtank66",comp_team,"surprise2")) {
										Attack(hAttacker,*iHumanptrX);
										AddSurplusUnit(hAttacker);
									}
									break;
								default:
									if (hAttacker=BuildObject("ivtank66",comp_team,"surprise3")) {
										Attack(hAttacker,*iHumanptrX);
										AddSurplusUnit(hAttacker);
									}
									break;
								}
							}
						}
					}
				}
			}
			//attack the bomber bay
			hTarget = GetObjectByTeamSlot(strat_team,DLL_TEAM_SLOT_BOMBERBAY);
			if (endgame && (IsAround(hTarget))) {
				if (mySide==SIDE_SCION) {
					for (iX=0; iX<(G66DifficultyLvl+1); ++iX) {
						if (hAttacker=BuildObject("fvtank66",comp_team,"surprise3")) {
							Attack(hAttacker,hTarget);
							AddSurplusUnit(hAttacker);
						}
					}
				}
				else {
					for (iX=0; iX<(G66DifficultyLvl+1); ++iX) {
						if (hAttacker=BuildObject("ivtank66",comp_team,"surprise3")) {
							Attack(hAttacker,hTarget);
							AddSurplusUnit(hAttacker);
						}
					}
				}
			}

			//reset the attack interval
			iContraInterval = time_count + BASE_CONTRA_INT + (GetNextRdmNum(1)%CONTRA_INT_STEP);
		}
	}

	/*
	// Avoid divide by zero if we set compforce to 3.
	int CompForceSkew=compForce*10;
	if(CompForceSkew >= 30)
		CompForceSkew=28;

	if((time_count % (30-CompForceSkew)) ==0)  // this speeds up resources
		AddScrap(comp_team,1);
	if (time_count%(11-NumHumans)==0)
		AddScrap(comp_team,1);
	if ((myForce) && (time_count%(100-(myForce*20))==0))
		AddScrap(strat_team,1);

	// An extra scrap boost? Why/how is this needed NM 3/5/02
	CompForceSkew=(compForce*10)-NumHumans+1;
	if(CompForceSkew >= 30)
		CompForceSkew=28;

	if (time_count%(30-CompForceSkew)==0)  // this speeds up resources
		AddScrap(comp_team,1);
	*/

	// Computer Team scrap boost
	//if (time_count%(30-(G66CPUStartForce*10)-NumHumans+1)==0) { 
	int iSBcheckInt = iSBinterval-((NumHumans-1)*5);
	if (iSBcheckInt<45) iSBcheckInt = 45;
	if ((time_count%iSBcheckInt)==0) {	//###Patch1.3
		if (mySide==SIDE_SCION) { //Scion
			AddScrap(comp_team,15);
			AddScrap(comp_team,((G66CPUScrapBoost*5)+(G66CPUScrapBoost*(NumHumans*3))));
			if (siege_on || endgame) AddScrap(comp_team,(G66CPUScrapBoost*15));
		}
		else {	//ISDF
			AddScrap(comp_team,12);
			AddScrap(comp_team,((G66CPUScrapBoost*4)+(G66CPUScrapBoost*(NumHumans*3))));
			if (siege_on || endgame) AddScrap(comp_team,(G66CPUScrapBoost*12));
		}
	}

	// Human Team scrap boost
	//if (time_count%(100-(G66HTStartForce*20))==0)
	//	AddScrap(strat_team,1);

	// Human Team reinforcements
	//	if (time_count%(100-(myForce*20))==0)
	//		AddScrap(strat_team,1);
	/*
	if (time_count%friend_reinforcement_time==0)
	{
		//AddToMessagesBox("Building Friendly Reinforcements!");
	#if defined	LOGFILE
		TIMEPRINT;
		TRACE(" - Building Human Team reinforcements\n");
	#endif

		if (HumanSide==SIDE_ISDF) {  //Human team is ISDF
			BuildObject("ivturr66",strat_team,"Turret1");
			BuildObject("ivturr66",strat_team,"Turret2");
			BuildObject("ivturr66",strat_team,"Turret3");
			
			BuildObject("ivscout66",strat_team,"Scout1");
			BuildObject("ivscout66",strat_team,"Scout2");
			BuildObject("ivscout66",strat_team,"Scout3");

			BuildObject("ivtank66",strat_team,"Tank1");
			BuildObject("ivtank66",strat_team,"Tank2");
			BuildObject("ivtank66",strat_team,"Tank3");
		}
		else {
			BuildObject("fvturr66",strat_team,"Turret1");
			BuildObject("fvturr66",strat_team,"Turret2");
			BuildObject("fvturr66",strat_team,"Turret3");
			
			BuildObject("fvscout",strat_team,"Scout1");
			BuildObject("fvscout",strat_team,"Scout2");
			BuildObject("fvscout",strat_team,"Scout3");

			BuildObject("fvtank66",strat_team,"Tank1");
			BuildObject("fvtank66",strat_team,"Tank2");
			BuildObject("fvtank66",strat_team,"Tank3");
		}

		// power ups?
		BuildObject("apammo",0,"ammo1");
		BuildObject("apammo",0,"ammo2");
		BuildObject("apammo",0,"ammo3");
		BuildObject("aprepa",0,"repair1");
		BuildObject("aprepa",0,"repair2");
		BuildObject("aprepa",0,"repair3");
	}
	*/

	/*
	//@@@
	if (myGoal==0) {
		powerup_counter++;
		if (powerup_counter%600==0) {
			if (!IsAround(powerup1)) {
				powerup1=BuildObject("apshdw",0,"power1");
			}
			if (!IsAround(powerup2)) {
				powerup2=BuildObject("apsstb",0,"power2");
				//powerup2=BuildObject("apfntn",0,"power2");
			}
			if (!IsAround(powerup3)) {
				powerup3=BuildObject("apffld",0,"power3");
				//powerup3=BuildObject("aptechx",0,"power3");
			}
			if (!IsAround(powerup4)) {
				powerup4=BuildObject("apspln",0,"power4");
			}
		}
	}
	*/

	//###Version2.0
	//power-up crate drops
	if (time_count%(friend_reinforcement_time/2)==0) {
		if (G66HTCrateDrops==CFG_ON) {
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
						case 2:		BuildObject("apfzapgun66", 0, vPosition);	break;
						case 3:		BuildObject("apfqteps66", 0, vPosition);	break;
						}
					}
					else {
						switch (GetNextRdmNum(0)%4) {
						default:	BuildObject("apfqteps66", 0, vPosition);	break;
						case 2:		BuildObject("apflaser66", 0, vPosition);	break;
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
	}

	//dispatch bomber or Fury at intervals
	if (mySide==SIDE_SCION) { //Scion
		if ((bFuryOnAttack) && (time_count==iFuryAttackInterval)) {
			if (!IsAround(hFurySpawn)) {
				hFurySpawn=BuildObject("fvsav",comp_team,"furyspwn");
				if (siege_on) {
					//pick a production unit to defend:
					hTarget = GetObjectByTeamSlot(comp_team,DLL_TEAM_SLOT_RECYCLER);
					if (!IsAround(hTarget)) {
						hTarget = GetObjectByTeamSlot(comp_team,DLL_TEAM_SLOT_FACTORY);
					}
					Defend2(hFurySpawn,hTarget);
					//AddToMessagesBox("Fury Defending");
				}
				else {
					hTarget = SelectTarget(GET_ANY);
					Attack(hFurySpawn,hTarget);
					//AddToMessagesBox("Fury Attack!");
				}
			}

		#if defined	LOGFILE
			TIMEPRINT;
			TRACE(" - Furies are Attacking Again!\n");
		#endif

			//ground fury attacks
			if (GetNextRdmNum(0)%3==0) {
				if (hAttacker=BuildObject("xvsat66",comp_team,"build1")) {
					Goto(hAttacker,"mbtattack");
				}
			}
			if (GetNextRdmNum(1)%5==0) {
				if (hAttacker=BuildObject("xvsat66",comp_team,"build2")) {
					Goto(hAttacker,"attack3");
				}
			}
			
			//set next attack time
			if (!siege_on) {
				iFuryAttackInterval = time_count + ((GetNextRdmNum(2)%7 + iBaseFuryInterval)*600 + (GetNextRdmNum(3)%30)*10);
			} else {
				iFuryAttackInterval = time_count + ((GetNextRdmNum(2)%7 + iBaseFuryInterval)*300 + (GetNextRdmNum(3)%30)*10);
			}
		}
	}
	else { //ISDF
		if ((IsAround(hBomber)) && (time_count==iBomberAttackInterval)) { 
			hTarget = SelectTarget(GET_ANY);
			Attack(hBomber,hTarget);
			//AddToMessagesBox("Bomber Attack!");

			if (!siege_on) {
				iBomberAttackInterval = time_count + ((GetNextRdmNum(2)%7 + iBaseBomberInterval)*600 + (GetNextRdmNum(3)%30)*10);
			} else {
				iBomberAttackInterval = time_count + ((GetNextRdmNum(2)%7 + iBaseBomberInterval)*300 + (GetNextRdmNum(3)%30)*10);
			}
		}
	}

	//Earthquakes ###Version2.0
	if (G66Quakes==CFG_ON) {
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
				iEQSound = StartSoundEffect("gquake00.wav");
				fEQMagnitude = float(((GetNextRdmNum(0)%5)+1) * 3);
				StartEarthQuake(fEQMagnitude);

				//start geysers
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

				//@@@start lava boilers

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
				StopSoundEffect(iEQSound);
				iEQInterval = time_count + ((((GetNextRdmNum(3)%5)*4) + 8)*600 + (GetNextRdmNum(4)%30)*8);
				iEQStatus=0;
				break;
			}
		}
	}
	} //start done

	// AIP switch logic
	if (start_done) {
	if (!endgame) {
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
				endgame=true;
				siege_on=true;
				anti_assault=false;
				early_game=false;
				late_game=false;
			#if defined	LOGFILE
				TIMEPRINT;
				TRACE(" - Switching to Endgame AIP\n");
			#endif
				DispatchLeaderUnits(GET_BASE);	//###Version2.0
				DispatchSupportUnits(GET_BASE);	//###Version2.0
				DispatchSurplusUnits(GET_BASE);	//###Version2.0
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
					if (mySide==SIDE_SCION) hAttacker=BuildObject("fvatank66",comp_team,"surprise1");
					else hAttacker=BuildObject("ivwalk",comp_team,"surprise1");
					if (hAttacker) {
						Goto(hAttacker,"hold1");
						AddSurplusUnit(hAttacker);
					}
					if (mySide==SIDE_SCION) hAttacker=BuildObject("fvatank66",comp_team,"surprise1");
					else hAttacker=BuildObject("ivwalk",comp_team,"surprise1");
					if (hAttacker) {
						Goto(hAttacker,"hold2");
						AddSurplusUnit(hAttacker);
					}
				}

				for (iX=0; iX<4; ++iX) {
					if (mySide==SIDE_SCION) hAttacker=BuildObject("fvtank66",comp_team,"surprise1");
					else hAttacker=BuildObject("ivtank66",comp_team,"surprise1");
					if (hAttacker) {
						Patrol(hAttacker,"patrol1");
						AddSurplusUnit(hAttacker);
					}
				}

				//if isdf, dispatch the bomber immediately, if it exists
				//reset the bomber interval at half normal
				if ((mySide==SIDE_ISDF) && (IsAround(hBomber))) { //ISDF
					hTarget = SelectTarget(GET_BASE);
					Attack(hBomber,hTarget);
					iBomberAttackInterval = time_count + ((GetNextRdmNum(0)%7 + iBaseBomberInterval)*300 + (GetNextRdmNum(1)%30)*10);
				}

				//place flying furies
				if (mySide==SIDE_SCION) {
					if (G66DifficultyLvl>CFG_LOW) {
						if (!IsAround(hSetFury1)) {
							if (hSetFury1=BuildObject("fvsav",comp_team,"Fury1")) {
								Patrol(hSetFury1,"Fury1");
							}
						}
						if (!IsAround(hSetFury2)) {
							if (hSetFury2=BuildObject("fvsav",comp_team,"Fury2")) {
								Patrol(hSetFury2,"Fury2");
							}
						}
					}
					if (G66DifficultyLvl>CFG_NORMAL) {
						if (!IsAround(hSetFury3)) {
							if (hSetFury3=BuildObject("fvsav",comp_team,"Fury3")) {
								Patrol(hSetFury3,"Fury3");
							}
						}
						if (!IsAround(hSetFury4)) {
							if (hSetFury4=BuildObject("fvsav",comp_team,"Fury4")) {
								Patrol(hSetFury4,"Fury4");
							}
						}
					}
				}
			}
		}
	}

	if (!endgame) {
		if (siege_on) {
			///////////////////////////////
			//IS THE SIEGE OVER?
			///////////////////////////////
			hNearestEnemy=GetNearestEnemy(hSiegeUnit);

			//if (GetDistance(hNearestEnemy,enemy_recycler) > 301.0f) {
			if (GetDistance(hNearestEnemy,hSiegeUnit) > (fSiegeDistance+1.0f)) {
				//			SetPlan("scioninstl.aip",comp_team);
				//SetCPUAIPlan(mySide,HumanSide,AIPTypeL);
				if (have_armory && have_service && have_tech && have_train) {
					//hTarget = GetObjectByTeamSlot(strat_team,DLL_TEAM_SLOT_RECYCLER);
					//if (!IsAround(hTarget)) {
					if (!IsAround(recycler)) {
						late_game=true;
						anti_assault=false;
						early_game=false;
						siege_on=false;

						DispatchLeaderUnits(GET_BASE);	//###Version2.0
						DispatchSupportUnits(GET_BASE);	//###Version2.0
						DispatchSurplusUnits(GET_BASE);	//###Version2.0

					#if defined	LOGFILE
						TIMEPRINT;
						TRACE(" - Switching to Cous de Gras AIP following Siege\n");
					#endif
						SetCPUAIPlan(mySide,HumanSide,AIPTypeC);
					}
					else {
						//////////////////////////////
						//SWITCH TO LATE-GAME AIP FILE
						//////////////////////////////
						late_game=true;
						anti_assault=false;
						early_game=false;
						siege_on=false;

						DispatchLeaderUnits(GET_BASE);	//###Version2.0
						DispatchSupportUnits(GET_BASE);	//###Version2.0
						DispatchSurplusUnits(GET_BASE);	//###Version2.0

					#if defined	LOGFILE
						TIMEPRINT;
						TRACE(" - Switching to Late-game AIP following Siege\n");
					#endif
						SetCPUAIPlan(mySide,HumanSide,AIPTypeL);
					}
				}
				else {
					//////////////////////////////
					//SWITCH TO EARLY-GAME AIP FILE
					//////////////////////////////
					late_game=false;
					anti_assault=false;
					early_game=true;
					siege_on=false;
				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Switching to Early-game AIP following Siege\n");
				#endif
					SelectEarlyAIP();	//###Version2.0
				}

				//release patroling lead units
				for (iX=0; iX<MAX_LEAD_UNITS; ++iX) {
					iLeadptrX = *(iLeadptr + iX);
					iLeadptrY = iLeadptrX + 1;
					if (*iLeadptrX==NULL) {
						break;
					}
					else if (*iLeadptrY==3) {
						if (IsAround(*iLeadptrX)) {
							//leader is awaiting dispatch
							*iLeadptrY=1;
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
		}  //end siege_on
		
		//else if (!siege_on) {
		else {
			///////////////////////////////
			//CHECK FOR SIEGE
			///////////////////////////////
			hNearestEnemy=GetNearestEnemy(hSiegeUnit);
			//if (GetDistance(hNearestEnemy,enemy_recycler) < 300.0f) { // under siege
			if (GetDistance(hNearestEnemy,hSiegeUnit) < fSiegeDistance) { // under siege
				//AddToMessagesBox("Enemy near - counting");
				siege_counter++;
			} 
			else {
				//AddToMessagesBox("No enemy near");
				siege_counter=0;
			}
			//if (siege_counter>450) { // 45 sec, if we don't change the sim rate :-)
			if (siege_counter>iSiegeDelay) {
				///////////////////////////////
				//SWITCH TO ANTI-SIEGE AIP FILE
				///////////////////////////////
				siege_on=true;
				anti_assault=false;
				early_game=false;
				late_game=false;
				//AddToMessagesBox("Switching to Siege AIP");
			#if defined	LOGFILE
				TIMEPRINT;
				TRACE(" - Switching to Siege AIP\n");
			#endif
				DispatchLeaderUnits(GET_BASE);	//###Version2.0
				DispatchSupportUnits(GET_BASE);	//###Version2.0
				DispatchSurplusUnits(GET_BASE);	//###Version2.0
				SetCPUAIPlan(mySide,HumanSide,AIPTypeS);

				//set interval for attacking assault units
				iContraInterval = time_count + BASE_CONTRA_INT + (GetNextRdmNum(0)%CONTRA_INT_STEP);

				//###Version2.0
				//dispatch reinforcements
				if (have_tech) {
					if (mySide==SIDE_SCION) hAttacker=BuildObject("fvatank66",comp_team,"surprise1");
					else hAttacker=BuildObject("ivwalk",comp_team,"surprise1");
					if (hAttacker) {
						Goto(hAttacker,"hold1");
						AddSurplusUnit(hAttacker);
					}

					if (mySide==SIDE_SCION) hAttacker=BuildObject("fvatank66",comp_team,"surprise1");
					else hAttacker=BuildObject("ivwalk",comp_team,"surprise1");
					if (hAttacker) {
						Goto(hAttacker,"hold2");
						AddSurplusUnit(hAttacker);
					}
				}

				for (iX=0; iX<4; ++iX) {
					if (mySide==SIDE_SCION) hAttacker=BuildObject("fvtank66",comp_team,"surprise1");
					else hAttacker=BuildObject("ivtank66",comp_team,"surprise1");
					if (hAttacker) {
						Patrol(hAttacker,"patrol1");
						AddSurplusUnit(hAttacker);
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
					else if ((*iLeadptrY==NULL) || (*iLeadptrY==0) || (*iLeadptrY==1)) {
						if (IsAround(*iLeadptrX)) {
							//leader is patrolling
							*iLeadptrY=3;
							if (IsOdfTypeFormat(*iLeadptrX,"vtank",GET_CFG)) {
							//if (IsOdfTypeFormat(*iLeadptrX,"vtank66a",GET_NAME)) {
								Patrol(*iLeadptrX,"patrol1");
							}
							else {
								if ((GetNextRdmNum(iX)%2)==0) {
									Goto(*iLeadptrX,"hold1");
								}
								else {
									Goto(*iLeadptrX,"hold2");
								}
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

				//place flying furies
				if (mySide==SIDE_SCION) {
					if (G66DifficultyLvl>CFG_LOW) {
						if (!IsAround(hSetFury1)) {
							if (hSetFury1=BuildObject("fvsav",comp_team,"Fury1")) {
								Patrol(hSetFury1,"Fury1");
							}
						}
						if (!IsAround(hSetFury2)) {
							if (hSetFury2=BuildObject("fvsav",comp_team,"Fury2")) {
								Patrol(hSetFury2,"Fury2");
							}
						}
					}
					if (G66DifficultyLvl>CFG_NORMAL) {
						if (!IsAround(hSetFury3)) {
							if (hSetFury3=BuildObject("fvsav",comp_team,"Fury3")) {
								Patrol(hSetFury3,"Fury3");
							}
						}
						if (!IsAround(hSetFury4)) {
							if (hSetFury4=BuildObject("fvsav",comp_team,"Fury4")) {
								Patrol(hSetFury4,"Fury4");
							}
						}
					}
				}
			}
		}  //end !siege_on

		if (!siege_on) {
			///////////////////////////////
			//IS ASSAULT OVER?
			///////////////////////////////
			//if ((anti_assault) && (assault_counter<3)) {
			if (anti_assault && (assault_counter<iAAThreshold)) {
				//hTarget = GetObjectByTeamSlot(strat_team,DLL_TEAM_SLOT_RECYCLER);
				//if (!IsAround(hTarget)) {
				if (!IsAround(recycler)) {
					late_game=true;
					anti_assault=false;
					early_game=false;
					siege_on=false;

					DispatchLeaderUnits(GET_BASE);	//###Version2.0
					DispatchSupportUnits(GET_BASE);	//###Version2.0
					DispatchSurplusUnits(GET_BASE);	//###Version2.0

				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Switching to Cous de Gras AIP following Siege\n");
				#endif
					SetCPUAIPlan(mySide,HumanSide,AIPTypeC);
				}
				else {
					//if (have_armory && have_service && have_tech && have_train) {
						//////////////////////////////
						//SWITCH TO LATE-GAME AIP FILE
						//////////////////////////////
						late_game=true;
						anti_assault=false;
						early_game=false;
						siege_on=false;

						DispatchLeaderUnits(GET_BASE);	//###Version2.0
						DispatchSupportUnits(GET_BASE);	//###Version2.0
						DispatchSurplusUnits(GET_BASE);	//###Version2.0

					#if defined	LOGFILE
						TIMEPRINT;
						TRACE(" - Switching to Late-game AIP following Assault\n");
					#endif
						SetCPUAIPlan(mySide,HumanSide,AIPTypeL);
					/*
					}
					else {
						//////////////////////////////
						//SWITCH TO EARLY-GAME AIP FILE
						//////////////////////////////
						late_game=false;
						anti_assault=false;
						early_game=true;
						siege_on=false;
					#if defined	LOGFILE
						TIMEPRINT;
						TRACE(" - Switching to Early-game AIP following Assault\n");
					#endif
						SelectEarlyAIP();	//###Version2.0
					}
					*/
				}
			}

			///////////////////////////////
			//IS ASSAULT APPARENT?
			///////////////////////////////
			//if ((!late_game) && (!siege_on) && (!anti_assault) && (assault_counter>2)) {
			//if ((!siege_on) && (!anti_assault) && (assault_counter>3)) {
			else if ((!anti_assault) && (assault_counter>=iAAThreshold)) {
				/////////////////////////////////
				//SWITCH TO ANTI-ASSAULT AIP FILE
				/////////////////////////////////
				anti_assault=true;
				early_game=false;
				late_game=false;
				siege_on=false;
				//AddToMessagesBox("Switching to Anti-Assault AIP");
			#if defined	LOGFILE
				TIMEPRINT;
				TRACE(" - Switching to Anti-assault AIP\n");
			#endif
				DispatchLeaderUnits(GET_BASE);	//###Version2.0
				DispatchSupportUnits(GET_BASE);	//###Version2.0
				DispatchSurplusUnits(GET_BASE);	//###Version2.0
				SetCPUAIPlan(mySide,HumanSide,AIPTypeA);

				//set interval for attacking assault units
				iContraInterval = time_count + BASE_CONTRA_INT + (GetNextRdmNum(1)%CONTRA_INT_STEP);
			} 
		}

		if (late_game && (!IsAround(recycler))) {
			late_game=true;
			anti_assault=false;
			early_game=false;
			siege_on=false;

			DispatchLeaderUnits(GET_BASE);	//###Version2.0
			DispatchSupportUnits(GET_BASE);	//###Version2.0
			DispatchSurplusUnits(GET_BASE);	//###Version2.0

		#if defined	LOGFILE
			TIMEPRINT;
			TRACE(" - Switching to Cous de Gras AIP following Late-game\n");
		#endif
			SetCPUAIPlan(mySide,HumanSide,AIPTypeC);
		}
		
		if (early_game) {
			//hTarget = GetObjectByTeamSlot(strat_team,DLL_TEAM_SLOT_RECYCLER);
			//if (!IsAround(hTarget)) {
			if (!IsAround(recycler)) {
				late_game=true;
				anti_assault=false;
				early_game=false;
				siege_on=false;

				DispatchLeaderUnits(GET_BASE);	//###Version2.0
				DispatchSupportUnits(GET_BASE);	//###Version2.0
				DispatchSurplusUnits(GET_BASE);	//###Version2.0

			#if defined	LOGFILE
				TIMEPRINT;
				TRACE(" - Switching to Cous de Gras AIP following Siege\n");
			#endif
				SetCPUAIPlan(mySide,HumanSide,AIPTypeC);
			}
			else {
				if (have_armory && have_service && have_tech && have_train) {
					//////////////////////////////
					//SWITCH TO LATE-GAME AIP FILE
					//////////////////////////////
					late_game=true;
					anti_assault=false;
					early_game=false;
					siege_on=false;

					DispatchLeaderUnits(GET_BASE);	//###Version2.0
					DispatchSupportUnits(GET_BASE);	//###Version2.0
					DispatchSurplusUnits(GET_BASE);	//###Version2.0

				#if defined	LOGFILE
					TIMEPRINT;
					TRACE(" - Switching to Late-game AIP\n");
				#endif
					SetCPUAIPlan(mySide,HumanSide,AIPTypeL);
				}
			}
		}
	} //end !endgame

	//array cleanup
	if ((time_count%ARRAY_CLEANUP)==0) 
	{
		for (iX=0; iX<MAX_HT_GUNTWRS; ++iX) {
			if (*(iHTGTptr+iX)==NULL) {
				bFoundIt = false;
				for (iN=iX; iN<MAX_HT_GUNTWRS; ++iN) {
					if (*(iHTGTptr+iN)!=NULL) {
						*(iHTGTptr+iX) = *(iHTGTptr+iN);
						*(iHTGTptr+iN) = NULL;
						bFoundIt = true;
					}
				}
				if (!bFoundIt) break;
			}
		}

		for (iX=0; iX<MAX_HT_EXTRS; ++iX) {
			if (*(iHTExtrptr+iX)==NULL) {
				bFoundIt = false;
				for (iN=iX; iN<MAX_HT_EXTRS; ++iN) {
					if (*(iHTExtrptr+iN)!=NULL) {
						*(iHTExtrptr+iX) = *(iHTExtrptr+iN);
						*(iHTExtrptr+iN) = NULL;
						bFoundIt=true;
					}
				}
				if (!bFoundIt) break;
			}
		}

		/*
		for (iX=0; iX<MAX_SUBVERT_UNITS; ++iX) {
			if (*(iSubvertptr+iX)==NULL) {
				bFoundIt = false;
				for (iN=iX; iN<MAX_SUBVERT_UNITS; ++iN) {
					if (*(iSubvertptr+iN)!=NULL) {
						*(iSubvertptr+iX) = *(iSubvertptr+iN);
						*(iSubvertptr+iN) = NULL;
						bFoundIt=true;
					}
				}
				if (!bFoundIt) break;
			}
		}*/

		for (iX=0; iX<MAX_SURPLUS_UNITS; ++iX) {
			if (*(iSurplusptr+iX)==NULL) {
				bFoundIt = false;
				for (iN=iX; iN<MAX_SURPLUS_UNITS; ++iN) {
					if (*(iSurplusptr+iN)!=NULL) {
						*(iSurplusptr+iX) = *(iSurplusptr+iN);
						*(iSurplusptr+iN) = NULL;
						bFoundIt=true;
					}
				}
				if (!bFoundIt) break;
			}
		}

		for (iX=0; iX<MAX_SERVICE_UNITS; ++iX) {
			iServiceptrX = *(iServiceptr+iX);
			if (*iServiceptrX==NULL) {
				bFoundIt = false;
				for (iN=iX; iN<MAX_SERVICE_UNITS; ++iN) {
					iServiceptrZ = *(iServiceptr+iN);
					if (*iServiceptrZ!=NULL) {
						*iServiceptrX++ = *iServiceptrZ;
						*iServiceptrZ++ = NULL;
						*iServiceptrX = *iServiceptrZ;
						*iServiceptrZ = NULL;
						bFoundIt=true;
					}
				}
				if (!bFoundIt) break;
			}
		}

		for (iX=0; iX<MAX_SUPPORT_UNITS; ++iX) {
			iSupportptrX = *(iSupportptr+iX);
			if (*iSupportptrX==NULL) {
				bFoundIt = false;
				for (iN=iX; iN<MAX_SUPPORT_UNITS; ++iN) {
					iSupportptrZ = *(iSupportptr+iN);
					if (*iSupportptrZ!=NULL) {
						*iSupportptrX++ = *iSupportptrZ;
						*iSupportptrZ++ = NULL;
						*iSupportptrX = *iSupportptrZ;
						*iSupportptrZ = NULL;
						bFoundIt=true;
					}
				}
				if (!bFoundIt) break;
			}
		}

		for (iX=0; iX<MAX_LEAD_UNITS; ++iX) {
			iLeadptrX = *(iLeadptr+iX);
			if (*iLeadptrX==NULL) {
				bFoundIt = false;
				for (iN=iX; iN<MAX_LEAD_UNITS; ++iN) {
					iLeadptrZ = *(iLeadptr+iN);
					if (*iLeadptrZ!=NULL) {
						*iLeadptrX++ = *iLeadptrZ;
						*iLeadptrZ++ = NULL;
						*iLeadptrX = *iLeadptrZ;
						*iLeadptrZ = NULL;
						bFoundIt=true;
					}
				}
				if (!bFoundIt) break;
			}
		}

		for (iX=0; iX<MAX_HUMAN_UNITS; ++iX) {
			iHumanptrX = *(iHumanptr+iX);
			if (*iHumanptrX==NULL) {
				bFoundIt = false;
				for (iN=iX; iN<MAX_HUMAN_UNITS; ++iN) {
					iHumanptrZ = *(iHumanptr+iN);
					if (*iHumanptrZ!=NULL) {
						*iHumanptrX++ = *iHumanptrZ;
						*iHumanptrZ++ = NULL;
						*iHumanptrX++ = *iHumanptrZ;
						*iHumanptrZ++ = NULL;
						*iHumanptrX = *iHumanptrZ;
						*iHumanptrZ = NULL;
						bFoundIt=true;
					}
				}
				if (!bFoundIt) break;
			}
		}
	}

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
	/*
	if ((IsOdfTypeFormat(h,"vscout66p", GET_NAME))
		|| (IsOdfTypeFormat(h,"vltank66p", GET_NAME))
		|| (IsOdfTypeFormat(h,"vtank66p", GET_NAME))
		|| (IsOdfFormat(h,"fvsent66p", GET_NAME))
		|| (IsOdfFormat(h,"ivmisl66p", GET_NAME))) {
		
		return true;
	}
	else {
		return false;
	}
	*/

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
	/*
	if ((IsOdfTypeFormat(h,"vscout66s", GET_NAME))
		|| (IsOdfTypeFormat(h,"vltank66s", GET_NAME))
		|| (IsOdfTypeFormat(h,"vtank66s", GET_NAME))
		|| (IsOdfTypeFormat(h,"vatank66s", GET_NAME))
		|| (IsOdfTypeFormat(h,"vwalk66s", GET_NAME))
		|| (IsOdfTypeFormat(h,"vserv66s", GET_NAME))
		|| (IsOdfTypeFormat(h,"vsent66s", GET_NAME))
		|| (IsOdfFormat(h,"fvarch66s", GET_NAME))
		|| (IsOdfFormat(h,"ivmbike66s", GET_NAME))
		|| (IsOdfFormat(h,"ivmisl66s", GET_NAME))
		|| (IsOdfFormat(h,"ivrckt66s", GET_NAME))
		|| (IsOdfFormat(h,"fvfscout66s", GET_NAME))) {
		return true;
	}
	else {
		return false;
	}
	*/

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
	/*
	if ((IsOdfTypeFormat(h,"vtank66a", GET_NAME))
		|| (IsOdfTypeFormat(h,"vatank66a", GET_NAME))
		|| (IsOdfTypeFormat(h,"vwalk66a", GET_NAME))
		|| (IsOdfFormat(h,"ivrckt66a", GET_NAME))
		|| (IsOdfFormat(h,"ivstank66x", GET_NAME))
		|| (IsOdfFormat(h,"fvatank66x", GET_NAME))
		|| (IsOdfFormat(h,"xvsat66x", GET_NAME))) {
		
		return true;
	}
	else {
		return false;
	}
	*/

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
	//int iRdmNum1;
	//int iRdmNum2;
	int iRdmNum;
	int iX;

	//iCurrentRdmNum++;
	//if (iCurrentRdmNum > (MAX_RDMNUMS-1)) iCurrentRdmNum = 0;
	//iRdmNum1 = (G66RandomNum[iCurrentRdmNum])%16384;
	//iRdmNum2 = time_count%16384;
	//iRdmNum = iRdmNum1 + iRdmNum2;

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
	Distance fThisDistance=0.0f;
	Distance fLeastDistance=0.0f;

	int *iLeadptrA;
	int *iServiceptrA = iServiceptrX;
	int *iServiceptrB = iServiceptrA + 1;
	
	for (int iL=0; iL<MAX_LEAD_UNITS; ++iL) {
		iLeadptrA = *(iLeadptr + iL);
		if ((*iLeadptrA!=NULL) 
			&& (!IsOdfTypeFormat(*iLeadptrA,"vtank", GET_CFG))) {	//###Version2.0
			//&& (!IsOdfTypeFormat(*iLeadptrA,"vtank66a", GET_NAME))) {	//###Version2.0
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
		//Follow(*iServiceptrA, enemy_recycler);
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

				//assign fvfscout66s only to xvsat66x
				if (IsOdfFormat(hSupport,"fvfscout66s",GET_NAME)) {
					if (IsOdfFormat(hLeader,"xvsat66x",GET_NAME)) {
					#if defined	LOGFILE
						TIMEPRINT;
						TRACE(" - Fury Scout assigned to Fury Tank\n");
					#endif
						Defend2(hSupport,hLeader);	
						*iSupportptrX=hLeader;
						break;
					}
				}

				else if (IsOdfTypeFormat(hLeader,"vtank", GET_CFG)) {
				//if (IsOdfTypeFormat(hLeader,"vtank66a", GET_NAME)) {
					if ((!IsOdfTypeFormat(hSupport,"vwalk", GET_CFG)) 
						&& (!IsOdfFormat(hSupport,"ivrckt", GET_CFG))) {
					//if ((!IsOdfFormat(hSupport,"fvwalk66s", GET_NAME)) 
					//	&& (!IsOdfFormat(hSupport,"ivrckt66s", GET_NAME))) {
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
void instantMission::DispatchSurplusUnits (int TargetType)
{
	int iX;
	Handle hTarget;

	//dispatch surplus units
	for (iX=0; iX<MAX_SURPLUS_UNITS; ++iX) {
		if (*(iSurplusptr+iX)==NULL) {
			break;
		}
		else if (IsAround(*(iSurplusptr+iX))) {
			if (!IsOdfFormat(*(iSurplusptr+iX),"fvartlef",GET_NAME)) {
				hTarget = SelectTarget(TargetType);
				Attack(*(iSurplusptr+iX), hTarget);
				//AddToMessagesBox("Surplus Unit Attacking");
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
			*iLeadptrY = 2;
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
void instantMission::SelectEarlyAIP (void)
{
	int stratchoice;
	//int stratchoice = turn_counter%2;

	if (G66EarlyAIP!=0)
		stratchoice = G66EarlyAIP-1;
	else
		//stratchoice = (time_count/10)%3;  //was modulus 2
		stratchoice = GetNextRdmNum(0)%3;  //was modulus 2

	// bias AIP selection according to difficulty level
	switch (G66DifficultyLvl) {
	case CFG_LOW:
		if (stratchoice>0) --stratchoice;
		break;
	case CFG_NORMAL:
		if ((stratchoice<1) && (GetNextRdmNum(1)%6>0)) stratchoice = 1;
		if ((stratchoice>1) && (GetNextRdmNum(1)%3>0)) stratchoice = 1;
		break;
	case CFG_HIGH:
		if (stratchoice<2) ++stratchoice;
		break;
	}


#if defined	LOGFILE
	TIMEPRINT;
	TRACE1(" - AIP Plan: %d\n", stratchoice+1);
#endif

	if (mySide==SIDE_SCION) {
		switch (stratchoice) {
		case 0:
		#ifdef TEST_INSTANT
			SetObjectiveOn(h);
			SetObjectiveName(h,"scioninst1");
		#endif
			SetCPUAIPlan(mySide,HumanSide,AIPType1);
			//AddToMessagesBox("AIP 1 Selected");
			break;
		case 1:
		#ifdef TEST_INSTANT
			SetObjectiveOn(h);
			SetObjectiveName(h,"scioninst2");
		#endif
			SetCPUAIPlan(mySide,HumanSide,AIPType2);
			//AddToMessagesBox("AIP 2 Selected");
			break;
		case 2:
#ifdef TEST_INSTANT
			SetObjectiveOn(h);
			SetObjectiveName(h,"scioninst3");
#endif
			SetCPUAIPlan(mySide,HumanSide,AIPType3);
			//AddToMessagesBox("AIP 3 Selected");
			break;
		}
	}
	else {
		switch (stratchoice) {
		case 0:
#ifdef TEST_INSTANT
			SetObjectiveOn(h);
			SetObjectiveName(h,"isdfinst1");
#endif
			SetCPUAIPlan(mySide,HumanSide,AIPType1);
			//AddToMessagesBox("AIP 1 Selected");
			break;
		case 1:
#ifdef TEST_INSTANT
			SetObjectiveOn(h);
			SetObjectiveName(h,"isdfinst2");
#endif
			SetCPUAIPlan(mySide,HumanSide,AIPType2);
			//AddToMessagesBox("AIP 2 Selected");
			break;
		case 2:
#ifdef TEST_INSTANT
			SetObjectiveOn(h);
			SetObjectiveName(h,"isdfinst3");
#endif
			SetCPUAIPlan(mySide,HumanSide,AIPType3);
			//AddToMessagesBox("AIP 3 Selected");
			break;
		}
	}

	//reset for random selection later
	G66EarlyAIP = 0;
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
