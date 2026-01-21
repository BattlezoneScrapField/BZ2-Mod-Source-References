//
// MPMission.cpp
// 
// Deathmatch DLL code for a simple multiplay game. Requires map with
// spawnpoints, optional powerups. 
//
// Converted to new DLL interface spec by Nathan Mates 2/23/99
//

#include "..\Shared\DLLBase.h"
#include "..\shared\MPMission.h"
#include <math.h>
#include <string.h>

#define VEHICLE_SPACING_DISTANCE (20.0f)

// WARNING: this can't go over 16 for now, as spawnpoints identified by team # now
#define MAX_CHECKPOINTS MAX_TEAMS

// ---------- Scoring Values-- these are delta scores, added to current score --------
const int ScoreForKillingCraft = 5;
const int ScoreForKillingPerson = 5;
const int ScoreForDyingAsCraft = -1;
const int ScoreForDyingAsPerson = -1;
// -----------------------------------------------

char OutTimeString[1024];
char StaticTempMsgStr[1024];

// Temporary name for blasting ODF names into while building
// them. *not* saved, do *not* count on its contents being valid
// next time the dll is called.
static char TempODFName[64];
static bool RaceSetObjective=false; // Done separately from regularly loaded varbs, done per-machine

// Don't do much at class creation; do in InitialSetup()
MPMission::MPMission(void) {
	MPb_count = &MPb_last - &MPb_first - 1;
	MPb_array = &MPb_first + 1;
	
	MPf_array = &MPf_first + 1;
	MPf_count = &MPf_last - &MPf_first - 1;
	
	MPh_array = &MPh_first + 1;
	MPh_count = &MPh_last - &MPh_first - 1;
	
	MPi_count = &MPi_last - &MPi_first - 1;
	MPi_array = &MPi_first + 1;
}

// Returns true if players can eject (or bail out) of their vehicles
// depending on the game type, false if they should be killed when
// they try and do so.
bool MPMission::GetCanEject(void)
{
	switch (MissionType)
		{
		case DMSubtype_Normal:
		case DMSubtype_KOH:
		case DMSubtype_Loot:
			return true;
					
		default:
			return false;
		}
}

// Returns true if players shouldn't be respawned as a pilot, but in
// a piloted vehicle instead, i.e. a snowspeeder.
bool MPMission::GetRespawnInVehicle(void)
{
	switch (MissionType)
		{
		case DMSubtype_Starwars:
		case DMSubtype_Race2:
		case DMSubtype_Normal2:
			return true;
					
		default:
			return false;
		}
}

// Objectifies the proper enemy stuff for starwars, depending on
// local player's team
void MPMission::StarwarsObjectifyEnemy(void)
{
	if(GetRaceOfTeam(GetLocalPlayerTeamNumber()) == 'i') {
		if(tug)
			SetObjectiveOff(tug); // Clear this in case it was on
		dustoff = GetHandle("launch_pad");
		SetObjectiveOn(dustoff);
		SetObjectiveName(dustoff, "Dustoff");
	}
	else { // Local player is rebel
		if(dustoff)
			SetObjectiveOff(dustoff); // Clear this in case it was on
		if(tug) {
			SetObjectiveOn(tug);
			SetObjectiveName(tug, "Tug");
		}
	}
}

// Given a race identifier, get the flag odf back
char *MPMission::GetInitialFlagODF(char Race)
{
	strcpy(TempODFName,"ioflag01");
	TempODFName[0]=Race;
	return TempODFName;
}

// Given a race identifier, get the pilot odf back
char *MPMission::GetInitialPlayerPilotODF(char Race)
{
	strcpy(TempODFName,"ispilo");
	TempODFName[0]=Race;
	return TempODFName;
}

// For a given team number, and a flag allowing randomization (subject
// to RandomizeType set from shell), returns an appropriate vehicle
// for the player
char *MPMission::GetNextVehicleODF(int TeamNum, bool Randomize)
{
	RandomizeType RType=Randomize_None; // Default
	if(Randomize) {
		if(RespawnType==1)
			RType=Randomize_ByRace;
		else if(RespawnType==2)
			RType=Randomize_Any;
	}

	return GetPlayerODF(TeamNum,RType);
}
	
// Sets up the side's commander's extra vehicles, such a recycler or
// more. Does *not* create the player vehicle for them,
// however. [That's to be done in SetupPlayer.] Safe to be called
// multiple times for each player on that team. 
//
// If Teamplay is off, this function is called once per player.
//
// If Teamplay is on, this function is called only on the
// _defensive_ team number for an alliance. 
void MPMission::SetupTeam(int Team)
{
	// Sanity checks: don't do anything that looks invalid
	if((Team<0) || (Team>=MAX_TEAMS))
		return;
	// Also, if we've already set up this team group, don't do anything
	if((IsTeamplayOn()) && (TeamIsSetUp[Team]))
		return;

	char TeamRace=GetRaceOfTeam(Team);

	if(IsTeamplayOn()) {
		SetMPTeamRace(WhichTeamGroup(Team),TeamRace); // Lock this down to prevent changes.
	}

	Vector Where;

	if(DMIsRaceSubtype[MissionType]) // Race-- everyone starts off at spawnpoint 0's position
		Where=GetSpawnpoint(0);
	else if(MissionType == DMSubtype_CTF) // CTF-- find spawnpoint by team # 
		Where=GetSpawnpoint(Team);
	else {
		Where=GetSafestSpawnpoint();

		// And randomize around the spawnpoint slightly so we'll
		// hopefully never spawn in two pilots in the same place
		Where=GetPositionNear(Where,AllyMinRadiusAway,AllyMaxRadiusAway);
	}


	if((IsTeamplayOn()) && (MissionType == DMSubtype_Starwars)) {
		char *odf=GetPlayerODF(Team);
		if (!strcmp(odf, "ivatst"))
			{
				Vector spot;
				spot.x = (Where.x + 15.0f);
				spot.z = (Where.z + 15.0f);
				spot.y=TerrainFindFloor(spot.x,spot.z);
				tug = BuildObject("ivtug", Team, spot);

				spot.x = (Where.x - 15.0f);
				spot.z = (Where.z - 15.0f);
				spot.y=TerrainFindFloor(spot.x,spot.z);
				Handle at = BuildObject("ivatst", Team, spot);
				SetGroup(at, 0);
				SetGroup(tug, 1);

				tugBuilt = true;
			}
	}

	// Store position we created them at for later
	TeamPos[3*Team+0]=Where.x;
	TeamPos[3*Team+1]=Where.y;
	TeamPos[3*Team+2]=Where.z;

	// Find location to place flag at
	if (MissionType == DMSubtype_CTF) { // CTF
		// Find place to drop flag from AIPaths list
		char DesiredName[32];
		sprintf(DesiredName,"base%d",Team);

		int i,pathCount;
		char **pathNames;
		GetAiPaths(pathCount, pathNames);
		for (i=0; i<pathCount; ++i) {
			char *label = pathNames[i];
			if(strcmp(label,DesiredName)==0) {
				int FlagH=BuildObject(GetInitialFlagODF(TeamRace), Team, label);
				if(Team==1)
					flag1=FlagH;
				else if(Team==6)
					flag2=FlagH;
			}
		}
		Handle base1 = GetHandle("base1");
		if (base1)
			SetAnimation(base1, "loop", 0);
		Handle base2 = GetHandle("base2");
		if (base2)
			SetAnimation(base2, "loop", 0);
	} // CTF Flag setup

	else if ((DMIsRaceSubtype[MissionType]) && (!RaceIsSetup)) { // Race. Gotta grab spawnpoint locations
		for(int i=0;i<MAX_TEAMS;i++) {
			SpawnPointHandles[i]=GetSpawnpointHandle(i);
			_ASSERTE(SpawnPointHandles[i]);
			Vector V=GetSpawnpoint(i);
			SpawnPointPos[3*i+0]=V.x;
			SpawnPointPos[3*i+1]=V.y;
			SpawnPointPos[3*i+2]=V.z;
		}
		RaceIsSetup=true;
	}

	if(IsTeamplayOn()) 
		for(int i=GetFirstAlliedTeam(Team);i<=GetLastAlliedTeam(Team);i++) 
			if(i!=Team) {
				// Get a new position near the team's central position
				Vector NewPosition=GetPositionNear(Where,AllyMinRadiusAway,AllyMaxRadiusAway);
						
						// In teamplay, store where offense players were created for respawns later
				TeamPos[3*i+0]=NewPosition.x;
				TeamPos[3*i+1]=NewPosition.y;
				TeamPos[3*i+2]=NewPosition.z;
			} // Loop over allies not the commander

	TeamIsSetUp[Team]=true;
}

// Sets up a player on the specified team, doing all necessary work--
// building a craft, etc.  This also calls SetupTeam to build anything
// for the team alliance or anything else that's needed. Returns the
// handle to the object built for this player
Handle MPMission::SetupPlayer(int Team)
{
	Handle PlayerH;
	Vector Where;

	if((Team<0) || (Team>=MAX_TEAMS))
		return 0; // Sanity check... do NOT proceed

	int TeamBlock=WhichTeamGroup(Team);

	if((!IsTeamplayOn()) || (TeamBlock<0)) {
				
		if(DMIsRaceSubtype[MissionType])
			Where=GetSpawnpoint(0); // Start at spawnpoint 0
		else
			Where=GetRandomSpawnpoint();

		// This player is their own commander; set up their equipment.
		SetupTeam(Team);
	}
	else {
		// Teamplay. Gotta put them near their commander. Also, always
		// ensure the recycler/etc has been set up for this team if we
		// know who they are
		SetupTeam(GetCommanderTeam(Team));

		// SetupTeam will fill in the TeamPos[] array of positions
		// for both the commander and offense players, so read out the
		// results
		Where.x=TeamPos[3*Team+0];
		Where.z=TeamPos[3*Team+2];
		Where.y=TerrainFindFloor(Where.x,Where.z);
	} // Teamplay setup

	if(DMIsRaceSubtype[MissionType]) { // Race. Start off near spawnpoint 0
		Where.x=SpawnPointPos[3*0+0];
		Where.y=SpawnPointPos[3*0+1];
		Where.z=SpawnPointPos[3*0+2];
		Where=GetPositionNear(Where,AllyMinRadiusAway,AllyMaxRadiusAway);
		NextRaceCheckpoint[Team]=1; // Heading towards sp 1
		TotalCheckpointsCompleted[Team]=0; // None so far
		RaceSetObjective=false;
	}

	PlayerH=BuildObject(GetPlayerODF(Team),Team,Where);
	if(!DMIsRaceSubtype[MissionType]) 
		SetRandomHeadingAngle(PlayerH);
	SetNoScrapFlagByHandle(PlayerH);

	// Have all players target the appropriate enemy
	if(MissionType == DMSubtype_Starwars)
		StarwarsObjectifyEnemy();

	// If on team 0 (dedicated server team), make this object gone from the world
	if(!Team)
		MakeInert(PlayerH);

	return PlayerH;
}

// Removes entry #i from the list, shuffles rest down. If
// ShouldKill, the craft forcibly removed first
void MPMission::DeleteTrackedVehicle(int i,bool ShouldKill)
{
	if(ShouldKill) {
		_ASSERTE(VehicleHandles[i]);
		RemoveObject(VehicleHandles[i]);
	}
	
	int j;
	for(j=i;j<(MAX_VEHICLES_TRACKED-1);j++)
		VehicleHandles[j]=VehicleHandles[j+1];
	VehicleHandles[MAX_VEHICLES_TRACKED-1]=0; // Clear out this slot
	
	if(NumVehiclesTracked)
		NumVehiclesTracked--;
}


// Adds a vehicle to the tracking list, and kills the oldest unpiloted one if 
void MPMission::AddAndCullVehicles(Handle NewCraft)
{
	_ASSERTE(NewCraft!=0);
	
	if(NumVehiclesTracked<MAX_VEHICLES_TRACKED)
		VehicleHandles[NumVehiclesTracked++]=NewCraft;
	
	// Clear out if we've got too many craft floating around.
	int CurNumPlayers=CountPlayers();
	if(NumVehiclesTracked> (CurNumPlayers+(CurNumPlayers>>1))) {
		int i;
		
		// Pass 1: delete all dead vehicles
		bool AnyChanges,Killable;
		do {
			AnyChanges=false;
			for(i=0;i<NumVehiclesTracked;i++) {
				if((VehicleHandles[i]==0) || (!IsAround(VehicleHandles[i]))) { //IsAround doesn't muck with the handle we pass in
					AnyChanges=true;
					DeleteTrackedVehicle(i,false);
				}
			} // Loop over all vehicles
		} while(AnyChanges);
		
		// Pass 2: also kill oldest non-piloted vehicle
		if(NumVehiclesTracked> (CurNumPlayers+(MAX_TEAMS>>1))) {
			bool CanKill=true;
			for(i=0;((i<NumVehiclesTracked) && (CanKill));i++) {
				_ASSERTE(VehicleHandles[i]);
				
				// Side effect to note: IsAliveAndPilot zeroes the handle
				// if pilot missing; that'd be bad for us here if we want
				// to manually remove it. Thus, we have a sacrificial varb
				Handle TempH=VehicleHandles[i];
				Killable=!IsAliveAndPilot(TempH); 
				
				if((Killable) || (TempH==0)) {
					_ASSERTE(VehicleHandles[i]);
					DeleteTrackedVehicle(i,true);
					CanKill=false;
				}
			}
		} // Gotta kill oldest vehicle
	}
}

// Do any initial setup needed
void MPMission::Init(void)
{
	if(MPi_array)
		memset(MPi_array,0,MPi_count*sizeof(int));
	if(MPf_array)
		memset(MPf_array,0,MPf_count*sizeof(float));
	if(MPh_array)
		memset(MPh_array,0,MPh_count*sizeof(Handle));
	if(MPb_array)
		memset(MPb_array,0,MPb_count*sizeof(bool));

	RaceSetObjective=false;

	DidOneTimeInit=true;
	_ASSERTE(IsNetworkOn());
	LastTeamInLead=DPID_UNKNOWN;

	KillLimit=GetVarItemInt("network.session.ivar0");
	TotalGameTime=GetVarItemInt("network.session.ivar1");
	// Skip ivar2-- player limit. Assume the netmgr takes care of that.
	int MissionTypePrefs=GetVarItemInt("network.session.ivar7");
	TotalRaceLaps=GetVarItemInt("network.session.ivar9"); // Just in case we're using this
	MissionType=MissionTypePrefs&0xFF;
	RespawnType=(MissionTypePrefs>>8) &0xFF;

	//	Handle PlayerH,playerEntryH;
	int LocalTeamNum=GetLocalPlayerTeamNumber(); // Query this from game

	// As the .bzn has a vehicle which may not be appropriate, we
	// must zap that player object and recreate them the way we want
	// them when the game starts up.
#if 0
	playerEntryH=GetPlayerHandle();
	if(playerEntryH) 
		RemoveObject(playerEntryH);
#endif

	// Do One-time server side init of varbs for everyone
	if((ImServer()) || (!IsNetworkOn())) {
		if(!CurrentGameTime)
			CurrentGameTime=TotalGameTime*60*10; // convert minutes to 1/10 seconds

		// And build local player
#if 0
		PlayerH=SetupPlayer(LocalTeamNum);
		SetAsUser(PlayerH,LocalTeamNum);
		AddPilotByHandle(PlayerH);
#endif
	} // Server or no network

	firstTime = false;

	if(MissionType == DMSubtype_Starwars)
		ClearTeamColors();  //Added to get rid of the team colors for the demo.
}


// Flags the appropriately 'next' spawnpoint as the objective
void MPMission::ObjectifyRacePoint(void)
{
	static int LastObjectified=-1;
	// First, clear all previous objectives
	for(int i=0;i<MAX_CHECKPOINTS;i++)
		SetObjectiveOff(SpawnPointHandles[i]); // Ensure these are all cleared off.
	int Idx=GetLocalPlayerTeamNumber();
	if(Idx>=0) {
#ifdef _DEBUG
		if(LastObjectified!=NextRaceCheckpoint[Idx]) {
			LastObjectified=NextRaceCheckpoint[Idx];
			sprintf(StaticTempMsgStr,"Objectifying %d",LastObjectified);
			AddToMessagesBox(StaticTempMsgStr);
		}
#endif

		Handle NextCheckpoint=SpawnPointHandles[NextRaceCheckpoint[Idx]];
		if(NextCheckpoint)
			SetObjectiveOn(NextCheckpoint);
		SetObjectiveName(NextCheckpoint, "Checkpoint");
	}
}

// Race-specific execute stuff.
void MPMission::ExecuteRace(void)
{
	if((!RaceSetObjective) || (!(ElapsedGameTime%10))) { // Race. Gotta set objectives properly
		RaceSetObjective=true;
		ObjectifyRacePoint();
	} // Periodic re-objectifying

	// Also, check if everyone's near their next checkpoint
	bool Advanced[MAX_TEAMS];
	bool AnyAdvanced=false;
	int i,j;

	for(i=0;i<MAX_TEAMS;i++) {
		Advanced[i]=false;
		Handle PlayerH=GetPlayerHandle(i);
		if(!PlayerH)
			continue; // Do nothing for them.

		Handle NextCheckpoint=SpawnPointHandles[NextRaceCheckpoint[i]];
		if(NextCheckpoint) {
			if(GetDistance(PlayerH, NextCheckpoint) < (35.0f)) {
				NextRaceCheckpoint[i]=(NextRaceCheckpoint[i]+1) & (MAX_CHECKPOINTS-1);
				ObjectifyRacePoint();
				AnyAdvanced=Advanced[i]=true;
				TotalCheckpointsCompleted[i]++;

				// Print out a message for local player upon lap completion
				if((!NextRaceCheckpoint[i]) && (i == GetLocalPlayerTeamNumber())) {
					if(TotalRaceLaps) 
						sprintf(StaticTempMsgStr,"Lap %d/%d Completed",(TotalCheckpointsCompleted[i]+1)/MAX_CHECKPOINTS,TotalRaceLaps);
					else
						sprintf(StaticTempMsgStr,"Lap %d Completed",(TotalCheckpointsCompleted[i]+1)/MAX_CHECKPOINTS);

					AddToMessagesBox(StaticTempMsgStr);
				}
			}
		} // NextCheckpoint exists
	} // Loop over all players

	// Give a point to someone if they made it to a checkpoint before anyone else did.
	if(AnyAdvanced) {
		for(i=0;i<MAX_TEAMS;i++) 
			if(Advanced[i]) {
				Handle PlayerH=GetPlayerHandle(i);

				bool LeadingPlayer=true;
				for(j=0;j<MAX_TEAMS;j++)
					if((i!=j) && (TotalCheckpointsCompleted[i]<=TotalCheckpointsCompleted[j]))
						LeadingPlayer=false;
				if(LeadingPlayer) {
					AddScore(PlayerH,1);
								
					if(i != LastTeamInLead) {
						sprintf(StaticTempMsgStr,"%s takes the lead",GetPlayerName(PlayerH));
						AddToMessagesBox(StaticTempMsgStr);
						LastTeamInLead=i;
					}
				}

				// Also check if leader completed a full lap
				LeadingPlayer=true;
				for(j=0;j<MAX_TEAMS;j++)
					if((i!=j) && (TotalCheckpointsCompleted[i]<TotalCheckpointsCompleted[j]))
						LeadingPlayer=false;
				if((LeadingPlayer) && (!NextRaceCheckpoint[i])) {
					int NumLapsCompleted=(TotalCheckpointsCompleted[i]+1)/MAX_CHECKPOINTS;

					if(TotalRaceLaps) 
						sprintf(StaticTempMsgStr,"Lap %d/%d completed by leader %s",
										NumLapsCompleted,TotalRaceLaps,GetPlayerName(PlayerH));
					else
						sprintf(StaticTempMsgStr,"Lap %d completed by leader %s",
										NumLapsCompleted,GetPlayerName(PlayerH));

					AddToMessagesBox(StaticTempMsgStr);
					if(NumLapsCompleted==TotalRaceLaps) {
						AddScore(PlayerH,100);
						NoteGameoverByScore(PlayerH);
						DoGameover(1.0f);
					}
								
				}
			}
	}
} // ExecuteRace()

// Called via execute, 1/10 of a second has elapsed. Update printed messages
void MPMission::UpdateGameTime(void)
{
	ElapsedGameTime++;

			// Are we in a time limited game?
	if(CurrentGameTime>0) {
		CurrentGameTime--;
		if(!(CurrentGameTime%10)) {
			int MinutesLeft=(CurrentGameTime/(10*60));
			int SecondsLeft=(CurrentGameTime/10)%60;
			sprintf(OutTimeString,"Time Left %02d:%02d\n",MinutesLeft,SecondsLeft);
			SetTimerBox(OutTimeString);

			// Also print this out more visibly at important times....
			if((!SecondsLeft) && ((MinutesLeft<=10) || (!(MinutesLeft%5))))
				AddToMessagesBox(OutTimeString);
			else if((!MinutesLeft) && (!(SecondsLeft%5)))
				AddToMessagesBox(OutTimeString);

		}

		// Game over due to timeout?
		if(!CurrentGameTime) {
			NoteGameoverByTimelimit();
			DoGameover(1.0f);
		}

	}
	else { // Infinite time game
		if(!(ElapsedGameTime%10)) {

			sprintf(OutTimeString,"Mission Time %02d:%02d\n",(ElapsedGameTime/(10*60)),(ElapsedGameTime/10)%60);
			SetTimerBox(OutTimeString);
		}
	}
}

// Starwars specific execute stuff-- victory conditions, etc.
void MPMission::ExecuteStarWars(void)
{
	int i;

	//Rebels win when tug dies.
	if ((!IsAlive(tug)) && (!gameWon) && (tugBuilt)) {
		// Figure out which side was playing the rebels, flag them as the winners...
		for(i=0;i<MAX_TEAMS;i++)
			if(GetRaceOfTeam(i)=='f') 
				NoteGameoverByLastTeamWithBase(WhichTeamGroup(i));
		DoGameover(5.0f); // 5 seconds from now
		gameWon = true;
	}
		
	//Empire wins if it gets near dustoff.
	if ((GetDistance(tug, dustoff)) < 75.0f) {
		// Figure out which side was playing the empire, flag them as the winners...
		for(i=0;i<MAX_TEAMS;i++)
			if(GetRaceOfTeam(i)=='i') 
				NoteGameoverByLastTeamWithBase(WhichTeamGroup(i));
		DoGameover(5.0f); // 5 seconds from now
		gameWon = true;
	}
			
	// Generic loop of things to do per player
	for(i=0;i<MAX_TEAMS;i++) {
		Handle PlayerH=GetPlayerHandle(i); // Grab person on team #i

		if(PlayerH) { // This person exists.
			char Race=GetRaceOfTeam(i);
			//Add health to empire vehicles when near tug.
			if((Race == 'i') && (GetDistance(PlayerH, tug) < 50.0f))
				AddHealth(PlayerH,10);
		}
	} // Loop over all players
}

void MPMission::Execute(void)
{
	// Always ensure we did this
	if (!DidOneTimeInit) {
		Init();
		Setup();
	}

	if(DMIsRaceSubtype[MissionType]) 
		ExecuteRace();
	else if(MissionType == DMSubtype_Starwars)
		ExecuteStarWars();

			// Do this as well...
	UpdateGameTime();

	// Check to see if someone was flagged as flying, and if they've
	// landed, build a new craft for them
	int i;
	for(i=0;i<MAX_TEAMS;i++)
		if(Flying[i]) {
			Handle PlayerH=GetPlayerHandle(i);
			if((PlayerH) && (!IsFlying(PlayerH))) {
				Flying[i]=false; // clear flag so we don't check until they're dead
				char *ODF=GetNextVehicleODF(i,true);
				Handle h=BuildEmptyCraftNear(PlayerH, ODF, i, RespawnMinRadiusAway, RespawnMaxRadiusAway);

				// Have all players target the appropriate enemy
				if(MissionType == DMSubtype_Starwars)
					StarwarsObjectifyEnemy();

				AddAndCullVehicles(h); // Clean things up if there are too many around

			}
		}

	// Mission scoring for KOH/CTF now done in main game, so we
	// don't need to do anything here

}

bool MPMission::AddPlayer(DPID id, int Team, bool IsNewPlayer)
{
	if (!DidOneTimeInit) {
		Init();
		Setup();
	}

	// Server does all building; client doesn't need to do anything
	if (IsNewPlayer) {
		Handle PlayerH=SetupPlayer(Team);
		SetAsUser(PlayerH,Team);
		AddPilotByHandle(PlayerH);
		SetNoScrapFlagByHandle(PlayerH);
	}

	return 1; // BOGUS: always assume successful
}

void MPMission::DeletePlayer(DPID id)
{
}

// Rebuilds pilot for the specified team
EjectKillRetCodes MPMission::RespawnPilot(Handle DeadObjectHandle,int Team)
{
	Vector Where; // Where they
	bool RespawnInVehicle=GetRespawnInVehicle();

	if(DMIsRaceSubtype[MissionType]) { // Race-- spawn back at last spawnpoint they were at.
		int LastSpawnAt=(NextRaceCheckpoint[Team]-1) & (MAX_CHECKPOINTS-1);
		Where.x=SpawnPointPos[3*LastSpawnAt+0];
		Where.y=SpawnPointPos[3*LastSpawnAt+1];
		Where.z=SpawnPointPos[3*LastSpawnAt+2];
	}
	else if((!IsTeamplayOn()) || (Team<1)) {
		Where=GetSafestSpawnpoint();
	}
	else {
		// Place them back where originally created
		Where.x=TeamPos[3*Team+0];
		Where.y=TeamPos[3*Team+1];
		Where.z=TeamPos[3*Team+2];
	}

	// Randomize starting position somewhat
	Where=GetPositionNear(Where,RespawnMinRadiusAway,RespawnMaxRadiusAway);

	if(!RespawnInVehicle)
		Where.y+=+25.0f; // Bounce them in the air to prevent multi-kills

	Handle NewPerson;
	if(RespawnInVehicle) 
		NewPerson=BuildObject(GetNextVehicleODF(Team,true),Team,Where);
	else {
		char Race=GetRaceOfTeam(Team);
		NewPerson=BuildObject(GetInitialPlayerPilotODF(Race),Team,Where);
	}

	SetAsUser(NewPerson,Team);

	AddPilotByHandle(NewPerson);
	SetRandomHeadingAngle(NewPerson);
	if(!RespawnInVehicle) 
		Flying[Team]=true; // build a craft when they land.

	// If on team 0 (dedicated server team), make this object gone from the world
	if(!Team)
		MakeInert(NewPerson);

	return DLLHandled; // Dead pilots get handled by DLL
}

// Subfunction of DeadObject-- gives the default # of points for the
// specified type of kill
void MPMission::UpdateKillsDeathsScores(int DeadObjectHandle, int KillersHandle, bool WasDeadPerson)
{
	// Give positive or negative points to killer, depending on
	// whether they killed enemy or ally
	if((DeadObjectHandle != KillersHandle) && (!IsAlly(DeadObjectHandle,KillersHandle))) {
		// Killed enemy...
		AddKills(KillersHandle,1); // Give them a kill
		if(WasDeadPerson)
			AddScore(KillersHandle,ScoreForKillingPerson);
		else
			AddScore(KillersHandle,ScoreForKillingCraft);
	}
	else {
		AddKills(KillersHandle,-1); // Suicide or teamkill counts as -1 kill
		if(WasDeadPerson)
			AddScore(KillersHandle,-ScoreForKillingPerson);
		else
			AddScore(KillersHandle,-ScoreForKillingCraft);
	}
			
	// Give points to killee-- this always increases
	AddDeaths(DeadObjectHandle,1);
	if(WasDeadPerson)
		AddScore(DeadObjectHandle,ScoreForDyingAsPerson);
	else
		AddScore(DeadObjectHandle,ScoreForDyingAsCraft);

			// Check to see if we have a KillLimit winner
	if((KillLimit) && (GetKills(KillersHandle)>=KillLimit)) {
		NoteGameoverByKillLimit(KillersHandle);
		DoGameover(1.0f);
	}
}


// An object has been killed. Give points as appropriate, respawn as needed
EjectKillRetCodes MPMission::DeadObject(int DeadObjectHandle, int KillersHandle, bool WasDeadPerson)
{
	UpdateKillsDeathsScores(DeadObjectHandle, KillersHandle, WasDeadPerson);

	// Get team number of who got waxed.
	int DeadTeam=GetTeamNum(DeadObjectHandle);
	if(DeadTeam==0)
		return DoEjectPilot; // Someone on neutral team always gets default behavior

			// If this was a dead pilot, we need to build another pilot back
			// at base. Otherwise, we just eject a pilot from the craft and
			// track them until they land before building a replacement.
	if(WasDeadPerson)
		return RespawnPilot(DeadObjectHandle,DeadTeam);
	else {
		// Don't build anything for them until they land.
		Flying[DeadTeam]=true;
		return DoEjectPilot;
	}
}

// Called from main code, someone wants to eject. Intercept, and
// behave as we want.
EjectKillRetCodes MPMission::PlayerEjected(Handle DeadObjectHandle)
{
	if(GetCurWorld() != 0) {
		return DoEjectPilot;
	}

	int DeadTeam=GetTeamNum(DeadObjectHandle);
	if(DeadTeam==0)
		return DLLHandled; // Invalid team. Do nothing

	// Update Deaths, Kills, Score for this player
	//	AddDeaths(DeadObjectHandle,1);
	//	AddKills(DeadObjectHandle,-1);
	//	AddScore(DeadObjectHandle,ScoreForDyingAsCraft-ScoreForKillingCraft);

	if(GetCanEject()) { // Flags saying if they can eject or not
		return DeadObject(DeadObjectHandle,DeadObjectHandle,false);
		//		return DoEjectPilot; 
	}
	else {
		// Can't eject, so put back at base by forcing a insta-kill as pilot
		return DeadObject(DeadObjectHandle,DeadObjectHandle,true);
	}
}

// Called from main code, someone killed. Behave as we want.
EjectKillRetCodes MPMission::ObjectKilled(int DeadObjectHandle, int KillersHandle)
{
	// We don't care about dead craft, only dead pilots, and also only
	// care about things in the lockstep world
	if(GetCurWorld() != 0) {
		return DoEjectPilot;
	}

	bool WasDeadPerson=IsPerson(DeadObjectHandle);
	if(GetRespawnInVehicle()) // CTF, Starwars-- force a "kill" back to base
		WasDeadPerson=true;

	return DeadObject(DeadObjectHandle,KillersHandle,WasDeadPerson);
}

// Called from main code, someone sniped. Behave as we want.
EjectKillRetCodes MPMission::ObjectSniped(int DeadObjectHandle, int KillersHandle)
{
	// We don't care about dead craft, only dead pilots, and also only
	// care about things in the lockstep world
	if(GetCurWorld() != 0) {
		return DoRespawnSafest;
	}

	// Dead person means we must always respawn a new person
	return DeadObject(DeadObjectHandle,KillersHandle,true);
}

bool MPMission::Load(bool missionSave)
{
	if (missionSave) {
		int i;

		// init bools
		if((MPb_array) && (MPb_count))
			for (i = 0; i < MPb_count; i++)
				MPb_array[i] = false;
		if((b_array) && (b_count))
			for (i = 0; i < b_count; i++)
				b_array[i] = false;

		// init floats
		if((MPf_array) && (MPf_count))
			for (i = 0; i < MPf_count; i++)
				MPf_array[i] = 0.0f;
		if((f_array) && (f_count))
			for (i = 0; i < f_count; i++)
				f_array[i] = 0.0f;

		// init handles
		if((MPh_array) && (MPh_count))
			for (i = 0; i < MPh_count; i++)
				MPh_array[i] = 0;
		if((h_array) && (h_count))
			for (i = 0; i < h_count; i++)
				h_array[i] = 0;

		// init ints
		if((MPi_array) && (MPi_count))
			for (i = 0; i < MPi_count; i++)
				MPi_array[i] = 0;
		if((i_array) && (i_count))
			for (i = 0; i < i_count; i++)
				i_array[i] = 0;

		return true;
	}

	bool ret = true;

	// bools
	if (MPb_array != NULL)
		ret=ret && Read(MPb_array, MPb_count);
	if (b_array != NULL)
		ret=ret && Read(b_array, b_count);

	// floats
	if (MPf_array != NULL)
		ret=ret && Read(MPf_array, MPf_count);
	if (f_array != NULL)
		ret=ret && Read(f_array, f_count);

	// Handles
	if (MPh_array != NULL)
		ret=ret && Read(MPh_array, MPh_count);
	if (h_array != NULL)
		ret=ret && Read(h_array, h_count);

	// ints
	if (MPi_array != NULL)
		ret=ret && Read(MPi_array, MPi_count);
	if (i_array != NULL)
		ret=ret && Read(i_array, i_count);

	return ret;
}

bool MPMission::PostLoad(bool missionSave)
{
	if (missionSave)
		return true;

	bool ret = true;

	ConvertHandles(MPh_array, MPh_count);
	ConvertHandles(h_array, h_count);

	// Have all players target the appropriate enemy
	if(MissionType == DMSubtype_Starwars)
		StarwarsObjectifyEnemy();

	return ret;
}

bool MPMission::Save(bool missionSave)
{
	if (missionSave)
		return true;

	bool ret = true;

	// bools
	if (MPb_array != NULL)
		ret=ret && Write(MPb_array, MPb_count);
	if (b_array != NULL)
		ret=ret && Write(b_array, b_count);

	// floats
	if (MPf_array != NULL)
		ret=ret && Write(MPf_array, MPf_count);
	if (f_array != NULL)
		ret=ret && Write(f_array, f_count);

	// Handles
	if (MPh_array != NULL)
		ret=ret && Write(MPh_array, MPh_count);
	if (h_array != NULL)
		ret=ret && Write(h_array, h_count);

	// ints
	if (MPi_array != NULL)
		ret=ret && Write(MPi_array, MPi_count);
	if (i_array != NULL)
		ret=ret && Write(i_array, i_count);

	return ret;
}

char *MPMission::GetNextRandomVehicleODF(int Team)
{
	return GetPlayerODF(Team);
}

// Keep Virtual function ptr table happy
void MPMission::SetRandomSeed(unsigned long seed) {}
void MPMission::SetWorld(int nextWorld) {}
void MPMission::ProcessCommand(unsigned long crc) {}
void MPMission::PostRun(void) {}
void MPMission::AddObject(Handle h) {}
void MPMission::DeleteObject(Handle h) {}
void MPMission::InitialSetup(void) {}
void MPMission::Setup(void) {}

