//
// Deathmatch01.cpp
// 
// Deathmatch DLL code for a simple multiplay game. Requires map with
// spawnpoints, optional powerups. 
//
// Converted to new DLL interface spec by Nathan Mates 2/23/99
//

#include "..\Shared\DLLBase.h"
#include "..\Shared\PUPMgr.h"
#include "..\Shared\Taunts.h"
#include "..\Shared\Trace.h"

#include <math.h>
#include <string.h>

//#define DEBUG_RABBIT 

const float VEHICLE_SPACING_DISTANCE= 20.0f;

// WARNING: this can't go over 16 for now, as spawnpoints identified by team # now
const int MAX_CHECKPOINTS=MAX_TEAMS;

const int MAX_AI_UNITS = 32;

// # of vehicles we track for culling to keep the map cleared
const int MAX_VEHICLES_TRACKED=(MAX_TEAMS) + (MAX_TEAMS>>1) + 2;

// How far away a new craft will be from the old one
const float RespawnMinRadiusAway=10.0f;
const float RespawnMaxRadiusAway=20.0f;

// How high up to respawn a pilot
const float RespawnPilotHeight=200.0f;

// How far allies will be from the commander's position
const float AllyMinRadiusAway=10.0f;
const float AllyMaxRadiusAway=30.0f;


// ---------- Scoring Values-- these are delta scores, added to current score --------
const int ScoreForKillingCraft = 5;
const int ScoreForKillingPerson = 5;
const int ScoreForDyingAsCraft = -1;
const int ScoreForDyingAsPerson = -1;

// Unlike Strat/MPI, these are always on.
const bool PointsForAIKill=true;
const bool KillForAIKill=true;

// -----------------------------------------------



char TempMsgString[1024];
char StaticTempMsgStr[1024];

// Temporary name for blasting ODF names into while building
// them. *not* saved, do *not* count on its contents being valid
// next time the dll is called.
static char TempODFName[64];
static bool RaceSetObjective=false; // Done separately from regularly loaded varbs, done per-machine

class Deathmatch01 : public DLLBase
{

private:
	int i_first,
		TotalGameTime,
		ElapsedGameTime,
		RemainingGameTime,
		KillLimit, // As specified from the shell
		MissionType,
		RespawnType,
		NumVehiclesTracked, 
		SpawnedAtTime[MAX_TEAMS],

		// How long a "spawn" kill lasts, in tenth of second ticks. If the
		// time since they were spawned to current is less than this, it's a
		// spawn kill, and not counted. From ivar13
		MaxSpawnKillTime, // long time, so we can debug this

		LastTauntPrintedAt,
		
		// Variables used during racing
		NextRaceCheckpoint[MAX_TEAMS],
		TotalCheckpointsCompleted[MAX_TEAMS],
		LastTeamInLead,
		TotalRaceLaps,
		// End of race varbs

		AIUnitSkill, // from ivar22, 0..3 or 4==random
		NumAIUnits, // Current count of AIs spawned in
		MaxAIUnits, // Limit of AIs
		AITeams[MAX_AI_UNITS], // Which team # was last assigned to the specified AI unit
		PowerupGotoTime[MAX_AI_UNITS], // How much time has elapsed on their quest for a powerup
		RabbitTeam,
		RabbitShooterTeam,
		RabbitMissingTurns, // how many turns they're MIA
		i_last;

	bool
	b_first,
		DidOneTimeInit,
		firstTime, gameWon, 
		Flying[MAX_TEAMS], // Flag saying we need to keep track of a specific player to build a craft when they land
		TeamIsSetUp[MAX_TEAMS],
		DMSetup,
		RaceIsSetup,
		HumansVsBots,
		RabbitMode,
		RabbitWasHuman,
		RabbitShooterWasHuman,
		AILastWentForPowerup[MAX_AI_UNITS], // flag saying they last went for 
		WeenieMode,
		ShipOnlyMode,
		b_last;

	float
	f_first,
		TeamPos[3*(MAX_TEAMS+1)], // Where they started out, used in respawning
		SpawnPointPos[3*(MAX_TEAMS+1)], // Used during race
		f_last;

	Handle
	h_first,
		flag1, flag2, carrier1, carrier2, base1, base2,
		VehicleHandles[MAX_VEHICLES_TRACKED],
		SpawnPointHandles[MAX_TEAMS], // Used during race
		AICraft[MAX_AI_UNITS],
		AITargets[MAX_AI_UNITS], // Whom each of those is aiming at.
		LastPlayerCraft[MAX_TEAMS], // for ShipOnly mode
		RabbitTarget,
		RabbitShooter,
		h_last;

protected:
	bool *b_array;
	int b_count;

	float *f_array;
	int f_count;

	int *h_array;
	int h_count;

	int *i_array;
	int i_count;

public:

	// Don't do much at class creation; do in InitialSetup()
	Deathmatch01(void) {
		b_count = &b_last - &b_first - 1;
		b_array = &b_first + 1;

		f_array = &f_first + 1;
		f_count = &f_last - &f_first - 1;

		h_array = &h_first + 1;
		h_count = &h_last - &h_first - 1;

		i_count = &i_last - &i_first - 1;
		i_array = &i_first + 1;
	}

	void AddObject(Handle h)
	{
		// Changed NM 11/22/01 - all AI is at skill 3 now by default.
		if(!IsPlayer(h)) {
			// Always get a random # to keep things in sync
			int UseSkill=(int)GetRandomFloat(4);
			if(UseSkill==4)
				UseSkill=3;

			if(AIUnitSkill<4)
				UseSkill=AIUnitSkill;

			SetSkill(h, UseSkill);

#if 0//def _DEBUG
			int t = GetTeamNum(h);
			if(t > 1) {
				//			SetCurHealth(h,GetCurHealth(h) >> 1); // These things blow up real good. :)
				SetCurHealth(h,GetCurHealth(h) >> 1); // These things blow up real good. :)
				SetMaxHealth(h,GetCurHealth(h) >> 1);
			}
#endif
		}
	}

	// Returns true if players can eject (or bail out) of their vehicles
	// depending on the game type, false if they should be killed when
	// they try and do so.
	bool GetCanEject(void)
		{
			if(ShipOnlyMode)
				return false;

			// Can't eject if the rabbit
			if((RabbitMode) && (GetPlayerHandle() == RabbitTarget))
				return false;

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
	bool GetRespawnInVehicle(void)
		{
			if(ShipOnlyMode)
				return true;

			switch (MissionType)
				{
				case DMSubtype_Race2:
				case DMSubtype_Normal2:
					return true;
					
				default:
					return false;
				}
		}

	// Given a race identifier, get the flag odf back
	char *GetInitialFlagODF(char Race)
		{
			strcpy(TempODFName,"ioflag01");
			TempODFName[0]=Race;
			return TempODFName;
		}

	// Given a race identifier, get the flag odf back
	char *GetInitialPlayerPilotODF(char Race)
		{
			strcpy(TempODFName,"ispilo");
			TempODFName[0]=Race;
			return TempODFName;
		}

	char *GetNextVehicleODF(int TeamNum, bool Randomize)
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
	
	char *GetNextRandomVehicleODF(int Team)
		{
			return GetPlayerODF(Team);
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

	void SetupTeam(int Team)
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
			else if(MissionType == DMSubtype_CTF) { // CTF-- find spawnpoint by team # 
				Where=GetSpawnpoint(Team);
				// And randomize around the spawnpoint slightly so we'll
				// hopefully never spawn in two pilots in the same place
				Where=GetPositionNear(Where,AllyMinRadiusAway,AllyMaxRadiusAway);
			}
			else {
				Where=GetSafestSpawnpoint();

				// And randomize around the spawnpoint slightly so we'll
				// hopefully never spawn in two pilots in the same place
				Where=GetPositionNear(Where,AllyMinRadiusAway,AllyMaxRadiusAway);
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

					// Move all spawnpoints back to team 0 so they don't
					// objectify as 'bot'
					SetTeamNum(SpawnPointHandles[i],0);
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

	// Tries to return a good target for the AI unit, orders them to go
	// after it.
	void FindGoodAITarget(const int Index)
	{
		// Sanity check - if this AI craft went MIA, clear handle
		Handle TempH = AICraft[Index];
		if(!IsAliveAndPilot(TempH)) {
			// Do we need to respawn them, or will this be picked up automatically?
			AICraft[Index] = 0;
			return;
		}

		// Rabbit mode? Hammer the "it" player, nothing else to do
		if((RabbitMode) && (AICraft[Index] != RabbitTarget)) {
			Handle TargetH=RabbitTarget;
			if(IsAlive(TargetH))
				Attack(AICraft[Index],RabbitTarget);
			return;
		}

		Handle NearestEnemy=GetNearestEnemy(AICraft[Index]);
		int i;
		for(i=1;i<MAX_TEAMS;i++) {
			Handle PlayerH=GetPlayerHandle(i);
			// Ignore any close-by pilots.
			if((NearestEnemy == PlayerH) && (IsAliveAndPilot(PlayerH)))
				NearestEnemy=0;
		}

		// Was our last action an attack? Consider powerups now.
		if(!AILastWentForPowerup[Index]) {
			Handle NearestObject=GetNearestObject(AICraft[Index]);

			if(IsOdf(NearestObject,"pspwn_1"))
				NearestObject=0; // Can't target these.
			else {
				float DistToEnemy=GetDistance(AICraft[Index],NearestEnemy);
				float DistToObject=GetDistance(AICraft[Index],NearestObject);

				// Consider objects a bit farther away than 
				if((fabsf(DistToEnemy - DistToObject) > 0.01f) && (DistToObject < (DistToEnemy * 1.2))) {
					Goto(AICraft[Index],NearestObject);
					AILastWentForPowerup[Index]=true;
					PowerupGotoTime[Index]=0;
					AITargets[Index]=NearestObject;
					return; // exit...
				} // Powerup is close
			} // Nearest is not a spawnpoint.
		}

		if(NearestEnemy) {
			// Nothing to do here-- Got the target
#if 0//def _DEBUG
			if(NearestEnemy == GetPlayerHandle())
				sprintf(StaticTempMsgStr,"AI %d -> Player",Index);
			else
				sprintf(StaticTempMsgStr,"AI %d -> AI",Index);
				AddToMessagesBox(StaticTempMsgStr);
#endif
		}
		else {
			// Nearest enemy scan failed (found pilot, too far,
			// something). Try harder.
			float BestDist=1e10f;
			Handle BestHandle=0;
			if(!HumansVsBots) {
				// Scan botlist..
				int i;
				for(i=0;i<NumAIUnits;i++) {
					// Can't attack self.
					if(i==Index)
						continue;
					// If don't have a craft for self, skip.
					if(!AICraft[Index])
						continue;

					Handle ThisBotH=AICraft[i];
					// If bot died, skip them.
					if(!IsAlive(ThisBotH))
						continue;
					// Skip friendly AIs
					if(IsAlly(AICraft[Index],AICraft[i]))
						continue;
					ThisBotH=AICraft[i];
					Handle MyH=AICraft[Index];
					float ThisDist = GetDistance(MyH,ThisBotH);
					if((ThisDist > 0.01f) && (ThisDist < BestDist)) {
						// Winner (of sorts). Store them.
						BestDist=ThisDist;
						BestHandle=AICraft[i];
					}
				} // Loop over all AI units.
			} // Isn't humans vs bots, so need to consider bots.

			int i;
			for(i=1;i<MAX_TEAMS;i++) {
				Handle PlayerH=GetPlayerHandle(i);
				if(!PlayerH)
					continue;
				Handle PlayerH2=PlayerH;

				// Skip human pilots in this phase (GetWhoShotMe will pick up other attacks)
				if(IsAliveAndPilot(PlayerH2))
					continue;

				Handle MyH=AICraft[Index];
				float ThisDist = GetDistance(MyH,PlayerH);
				if((ThisDist > 0.01f) && (ThisDist < BestDist)) {
					// Winner (of sorts). Store them.
					BestDist=ThisDist;
					BestHandle=PlayerH;
				}
			}// loop over all teams.

			if(BestHandle) {
				NearestEnemy=BestHandle;
			}
			else {
#ifdef _DEBUG
				sprintf(StaticTempMsgStr,"Ack. No targets!\n");
				AddToMessagesBox(StaticTempMsgStr);
#endif
			}
		} // Fallback for things.

		AITargets[Index]=NearestEnemy;
		// Charge!
		if(NearestEnemy) {
			Attack(AICraft[Index],AITargets[Index]);
#ifdef _DEBUG
			int MyTeam=GetTeamNum(AICraft[Index]);
			int TheirTeam=GetTeamNum(NearestEnemy);

			int ii,NumActiveBots =0;
			for(ii=0;ii<NumAIUnits;ii++) {
				if(AICraft[ii])
					NumActiveBots++;
			}
			sprintf(StaticTempMsgStr,"Bot on team %d -> team %d (%d,%d/%d)\n",MyTeam,TheirTeam,
							NumActiveBots,NumAIUnits,MaxAIUnits);
			AddToMessagesBox(StaticTempMsgStr);
#endif
		}
		AILastWentForPowerup[Index]=false; // In combat mode!
	}

	// Sets up the specified AI unit, first time or later.
	void SetupAI(int Index)
	{
		int i;

		// Do we need to assign this AI to a team? Do so if never
		// previously assigned, or there's a human on their last-assigned
		// team.
		if((!AITeams[Index]) || (TeamIsSetUp[AITeams[Index]])) {
			int OpenTeams[MAX_TEAMS];
			memset(OpenTeams,0,sizeof(OpenTeams)); // assume not for now.

			int NumOpenTeams=0;
			for(i=1;i<MAX_TEAMS;i++) {
				// Do we need to cull the list of humans? If no human's on
				// that team anymore, clear our tracking for it.
				if((TeamIsSetUp[i]) && (!GetPlayerHandle(i)))
					TeamIsSetUp[i]=false;

				if(!TeamIsSetUp[i])
					OpenTeams[NumOpenTeams++] = i;
			}
			
			// All bots are on team 15 if vs humans
			if(RabbitMode)
				AITeams[Index]=14; // until they become 'it', and on team 15
			else if(HumansVsBots)
				AITeams[Index]=15;
			// Humans took all teams? Gonna have to put this on a completely
			// random one.
			else if(!NumOpenTeams) {
				AITeams[Index]=((int)GetRandomFloat(14.0f))+1; // skip team 0;
			}
			else {
				// Skew distribution towards the end of the team # range, as
				// humans are much less likely to be on any of those teams
				if(GetRandomFloat(1.0f) < 0.9f) {
					memset(OpenTeams,0,sizeof(OpenTeams)); // assume not for now.
					NumOpenTeams=0;
					for(i=9;i<MAX_TEAMS;i++) {
						if(!TeamIsSetUp[i])
							OpenTeams[NumOpenTeams++] = i;
					}

					AITeams[Index]=OpenTeams[(int)GetRandomFloat(NumOpenTeams)];
					_ASSERTE((AITeams[Index] < MAX_TEAMS) && (AITeams[Index] != 0)) ;
				} // 90% of time.
				else {
					// Put a CPU player on a lower-numbered team.
					AITeams[Index]=OpenTeams[(int)GetRandomFloat(NumOpenTeams)];
					_ASSERTE((AITeams[Index] < MAX_TEAMS) && (AITeams[Index] != 0)) ;
				}
			} // Open teams w/o humans on them.
		} // Haven't picked a good team for this AI unit yet.

		// Ok, we have a team for them in AITeams[Index]. Build a random craft for them.

		// Find a valid human user, and use them to read the vehicles list.
		int APlayerTeam=1; // Absolute fallback, if you must
		for(i=0;i<MAX_TEAMS;i++) {
			if((TeamIsSetUp[i]) && (GetPlayerHandle(i)))
				APlayerTeam=i;
		}

		Vector Where=GetSafestSpawnpoint();
		// Somewhere near the spawnpoint..
		Where = GetPositionNear(Where,AllyMinRadiusAway,AllyMaxRadiusAway);
		// Bounce them up a little.
		Where.y += 2+GetRandomFloat(4);
		char *NewCraftsODF=GetPlayerODF(APlayerTeam,Randomize_Any);

		AICraft[Index] = BuildObject(NewCraftsODF,AITeams[Index],Where);
		SetRandomHeadingAngle(AICraft[Index]);
		SetNoScrapFlagByHandle(AICraft[Index]);
		AddPilotByHandle(AICraft[Index]);

#if 0//def _DEBUG
		sprintf(StaticTempMsgStr,"Spawning AI craft '%s' on team %d. Handle=%08X",
						NewCraftsODF,AITeams[Index],AICraft[Index]);
		AddToMessagesBox(StaticTempMsgStr);
#endif

		// Ok, find a 'victim' for this AI unit. :)
		FindGoodAITarget(Index);
	} // SetupAI()

	void ObjectifyRabbit(void)
	{
		Handle PlayerH=GetPlayerHandle();
		if(PlayerH == RabbitTarget) {
		}
		else {
			// Force-reset this.
			SetObjectiveOff(RabbitTarget);
			SetObjectiveOn(RabbitTarget);
			SetObjectiveName(RabbitTarget, "Wabbit!");
			//			SetUserTarget(RabbitTarget);
		}
	}

	// This handle is the new rabbit. Target them!
	void SetNewRabbit(const Handle h)
	{
		//		Trace(("SetNewRabbit(%08X)\n",h));
		char ODFName[32];
		memset(ODFName,0,sizeof(ODFName)); // Do this *before*every* call like this
		IsOdf(h,ODFName);
		Trace(("SetNewRabbit(%08X...), odf %s\n",h,ODFName));

		// Ignore invalid handle.
		if(!h)
			return;

		Handle h2 = h;
		if(!IsAround(h2)) {
			Trace(("ERROR: don't set the rabbit to something that doesn't exist!\n"));
			return;
		}


		RabbitMissingTurns = 0; // always clear this

		// Remove old objectification
		SetObjectiveOff(RabbitTarget);

		RabbitTarget = h;
		RabbitShooter = 0;
		//		RabbitShooterWasHuman = false;
		//		RabbitShooterTeam = 0;

		if(!IsPlayer(h)) {
			RabbitWasHuman=false;
			RabbitTeam=0;
			SetTeamNum(h,15); // Force a different team #, so AI will target them.
		}
		else {
			RabbitWasHuman=true;
			RabbitTeam=GetTeamNum(h);
		}

		int i;

		bool FoundIt = false;
		for(i=1;i<MAX_TEAMS;i++) {
			Handle PlayerH=GetPlayerHandle(i);
			if(PlayerH == RabbitTarget) {
				Trace(("New Rabbit is human, team %d\n",i));
				FoundIt = true;
			}
		}

		if(!FoundIt) {
			Trace(("New Rabbit isn't human, handle %08X\n",RabbitTarget));
		}

		// Reset targets for all bots
		for(i=0;i<NumAIUnits;i++) {
			if(AICraft[i] == h)
				continue; // do nothing...
			FindGoodAITarget(i);
		}

		// Also, reset objectives the local player.
		Handle PlayerH=GetPlayerHandle();
		if(PlayerH == RabbitTarget) {
			// We're the victim. Let them know.
			AddToMessagesBox("It's wabbit hunting season. Do you feel lucky?");
		}
		else {
			ObjectifyRabbit();
		}

	} // end of SetNewRabbit.

	Handle SetupPlayer(int Team)
	{
		Handle PlayerH;
			Vector Where;

			if((Team<0) || (Team>=MAX_TEAMS))
				return 0; // Sanity check... do NOT proceed

			SpawnedAtTime[Team]=ElapsedGameTime; // Note when they spawned in.

			int TeamBlock=WhichTeamGroup(Team);

			if((!IsTeamplayOn()) || (TeamBlock<0)) {
				
				if(DMIsRaceSubtype[MissionType])
					Where=GetSpawnpoint(0); // Start at spawnpoint 0
				else
					Where=GetRandomSpawnpoint();

				// And randomize around the spawnpoint slightly so we'll
				// hopefully never spawn in two pilots in the same place
				Where=GetPositionNear(Where,AllyMinRadiusAway,AllyMaxRadiusAway);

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

			// If on team 0 (dedicated server team), make this object gone from the world
			if(!Team)
				MakeInert(PlayerH);

			return PlayerH;
		}

	void InitialSetup(void)
		{
			DidOneTimeInit = false;
			firstTime = true;
			DMSetup = false;
		}

	// Collapses the tracked vehicle list so there are no holes (values
	// of 0) in it, puts the updated count in NumVehiclesTracked
	void CrunchTrackedVehicleList(void)
	{
		int i,j=0;
		for(i=0;i<MAX_VEHICLES_TRACKED;i++) {
			if(VehicleHandles[i]) {
				VehicleHandles[j] = VehicleHandles[i];
				j++;
			}
		}

		NumVehiclesTracked = j; // idx of the first empty slot

		// Zero out the rest of the array
		for(j=NumVehiclesTracked;j<MAX_VEHICLES_TRACKED;j++) {
			VehicleHandles[j] = 0;
		}

#ifdef _DEBUG
		// Sanity check on array!
		for(j=0;j<NumVehiclesTracked;j++) {
			_ASSERTE(VehicleHandles[j]);
		}
#endif
	}


	// Adds a vehicle to the tracking list, and kills the oldest unpiloted one if 
	void AddAndCullVehicles(Handle NewCraft)
	{
		_ASSERTE(NewCraft!=0);

		// Don't overflow buffer!
		if(NumVehiclesTracked<MAX_VEHICLES_TRACKED)
			VehicleHandles[NumVehiclesTracked++]=NewCraft;

		int i,j;
		bool AnyChanges;

		// Part 1: if any human player is in a craft in our list, we
		// don't want to bother looking at that craft ever again.
		AnyChanges = false;
		for(i=1;i<MAX_TEAMS;i++) {
			Handle PlayerH=GetPlayerHandle(i);
			if(PlayerH) {
				for(j=0;j<MAX_VEHICLES_TRACKED;j++) {
					if(VehicleHandles[j] == PlayerH) {
						VehicleHandles[j] = 0; // 'forget' about it.
						AnyChanges = true;
					}
				}
			}
		}

		// Tweak the list if needed.
		if(AnyChanges)
			CrunchTrackedVehicleList();

		// Clear out stale handles from our list if we've got too many
		// craft floating around.
		int CurNumPlayers = CountPlayers();
		int MaxEmpties = CurNumPlayers+(CurNumPlayers>>1); // 150% of # of players on map

		if(NumVehiclesTracked > MaxEmpties) {
			AnyChanges = false;
			for(i=0;i<NumVehiclesTracked;i++) {
				_ASSERTE(VehicleHandles[i]);
				if(!IsAround(VehicleHandles[i])) {
					VehicleHandles[i] = 0; // clear this...
					AnyChanges = true;
				}
			}

			if(AnyChanges)
				CrunchTrackedVehicleList();
		}

		// If we still have too many, then nuke the oldest vehicle(s)
		// over our limit.
		if(NumVehiclesTracked > MaxEmpties) {
			int KillCount = NumVehiclesTracked - MaxEmpties; // # to kill

			AnyChanges = false;
			for(i=0;i<NumVehiclesTracked;i++) {
				_ASSERTE(VehicleHandles[i]);
				// Side effect to note: IsAliveAndPilot zeroes the handle if
				// pilot missing; that'd be bad for us here if we want to
				// manually remove it. Thus, we have a sacrificial varb
				Handle TempH=VehicleHandles[i];
				if(!IsAliveAndPilot(TempH)) {
					RemoveObject(VehicleHandles[i]);
					VehicleHandles[i] = 0;
					AnyChanges = true;
					KillCount--;
				}
				if(KillCount < 1)
					break;
			} // loop over tracked vehicles

			if(AnyChanges)
				CrunchTrackedVehicleList();
		} // Still too many

	} // AddAndCullVehicles()


	void Init(void)
		{
			if(i_array)
				memset(i_array,0,i_count*sizeof(int));
			if(f_array)
				memset(f_array,0,f_count*sizeof(float));
			if(h_array)
				memset(h_array,0,h_count*sizeof(Handle));
			if(b_array)
				memset(b_array,0,b_count*sizeof(bool));

			RaceSetObjective=false;

			DidOneTimeInit=true;
			_ASSERTE(IsNetworkOn());
			LastTeamInLead=DPID_UNKNOWN;

			KillLimit=GetVarItemInt("network.session.ivar0");
			TotalGameTime=GetVarItemInt("network.session.ivar1");
			// Skip ivar2-- player limit. Assume the netmgr takes care of that.
			int MissionTypePrefs=GetVarItemInt("network.session.ivar7");
			TotalRaceLaps=GetVarItemInt("network.session.ivar9"); // Just in case we're using this

			MaxSpawnKillTime=10*GetVarItemInt("network.session.ivar13"); // convert seconds to 1/10 ticks
			if(MaxSpawnKillTime < 0)
				MaxSpawnKillTime=0; // sanity check

			MissionType=MissionTypePrefs&0xFF;
			RespawnType=(MissionTypePrefs>>8) &0xFF;

			NumAIUnits=0;
			MaxAIUnits=0;
			if(!DMIsRaceSubtype[MissionType]) {
				MaxAIUnits=GetVarItemInt("network.session.ivar9");
				if(MaxAIUnits >= MAX_AI_UNITS)
					MaxAIUnits = MAX_AI_UNITS; 
			}

			AIUnitSkill=GetVarItemInt("network.session.ivar22");
			if((AIUnitSkill < 0) || (AIUnitSkill >4))
				AIUnitSkill=3;

			HumansVsBots=(bool)GetVarItemInt("network.session.ivar16");
			RabbitMode=(bool)GetVarItemInt("network.session.ivar23");

			WeenieMode=(bool)GetVarItemInt("network.session.ivar19");
			ShipOnlyMode=(bool)GetVarItemInt("network.session.ivar25");

			Handle PlayerH,playerEntryH;
			int LocalTeamNum=GetLocalPlayerTeamNumber(); // Query this from game

			// As the .bzn has a vehicle which may not be appropriate, we
			// must zap that player object and recreate them the way we want
			// them when the game starts up.
			playerEntryH=GetPlayerHandle();
			if(playerEntryH) 
				RemoveObject(playerEntryH);

			// Do One-time server side init of varbs for everyone
			if((ImServer()) || (!IsNetworkOn())) {
				if(!RemainingGameTime)
					RemainingGameTime=TotalGameTime*60*10; // convert minutes to 1/10 seconds

				// And build local player
				PlayerH=SetupPlayer(LocalTeamNum);
				SetAsUser(PlayerH,LocalTeamNum);
				AddPilotByHandle(PlayerH);

#if 0//def _DEBUG
				GiveWeapon(PlayerH,"gstatic");
#endif

				// First player becomes the rabbit target
				if((RabbitMode) && (RabbitTarget == 0)) {
					SetNewRabbit(PlayerH);
				}
				
			} // Server or no network

			PUPMgr::Init();
			firstTime = false;

			if(0)
				ClearTeamColors();  //Added to get rid of the team colors for the demo.
		}


	// Flags the appropriately 'next' spawnpoint as the objective
	void ObjectifyRacePoint(void)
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


	// Rabbit-specific execute stuff. Kill da wabbit! Kill da wabbit!
	void ExecuteRabbit(void)
	{
		// Rebuild the rabbit if they're missing for more than a half
		// second...
		Handle RabbitH=RabbitTarget;
		if(IsAround(RabbitH)) {

			RabbitMissingTurns=0;
			// Account for human hopping out of craft (which would keep the
			// rabbit designation, while the pilot is the true rabbit)
			if((RabbitWasHuman) && (RabbitH != GetPlayerHandle(RabbitTeam))) {
				// Unobjectify the old craft.
				//				SetObjectiveOff(RabbitH);
				SetNewRabbit(GetPlayerHandle(RabbitTeam));
			}
		}
		else {
			Trace(("Rabbit (%08X) has gone missing :(\n",RabbitH));
			RabbitMissingTurns++;
		}

		// Track the rabbit shooter in case they died/switched vehicles, etc
		if((RabbitShooterWasHuman) && (RabbitShooter != GetPlayerHandle(RabbitShooterTeam))) {
			RabbitShooter = GetPlayerHandle(RabbitShooterTeam);
			Trace(("Resetting shooter to be handle %08X on team %d\n",RabbitShooter,RabbitShooterTeam));
		}
	
		if(RabbitMissingTurns > 1) {
			// Do the in-depth search for a new target
			RabbitH=RabbitTarget;
			if(!IsAround(RabbitH)) {
				// Uhoh. Lost the target. :(
				if(RabbitWasHuman) {
					// Move to current vehicle on that team.
					SetNewRabbit(GetPlayerHandle(RabbitTeam));
				}
			}

			RabbitH=RabbitTarget;
			if(!IsAround(RabbitH)) {
				// Still gone? Gotta rebuild target.
				RabbitH=RabbitShooter; // last person to shoot them...
				if(IsAround(RabbitH)) {
					SetNewRabbit(RabbitShooter);
				}
				else {
					// Gone, no known shooter. Pick a semi-random human to take
					// over. The timestep at which this occurrs should be fairly
					// random
					int i;
					for(i=0;i<MAX_TEAMS;i++) {
						int T2=(ElapsedGameTime+i) % MAX_TEAMS;
						Handle PlayerH=GetPlayerHandle(T2);
						if(T2 && PlayerH) {
							SetNewRabbit(PlayerH);
							break; // out of this for loop
						}
					}
					AddToMessagesBox("Reset the rabbit... it's hunting season!");
					Trace(("Reset the rabbit... it's hunting season!"));
				}
			}
		}

		// If the rabbit's MIA, skip this.
		RabbitH=RabbitTarget;
		if(!IsAround(RabbitH))
			return; // Can't do a thing here.

		// Update the last *other* person to hit me, only overriding if
		// valid data
		Handle LastShooter=GetWhoShotMe(RabbitTarget);
		Trace(("LastShooter = %08X\n",LastShooter));
		int i;
		if((LastShooter) && (LastShooter != RabbitTarget) && (LastShooter != RabbitShooter)) {

			// Workaround- if player (craft) was rabbit shooter, but they
			// died as a pilot, LastShooter will the craft that did the
			// shooting. So, reassign to player if they're still around.
			int LastShooterTeam = GetTeamNum(LastShooter);
			if((LastShooterTeam == RabbitShooterTeam) || (RabbitShooterTeam == 0)) {
				Handle temph = GetPlayerHandle(RabbitShooterTeam);
				if(temph)
					LastShooter = temph;
			}

			RabbitShooter=LastShooter;

			// Preclear this...
			RabbitShooterWasHuman = false;
			RabbitShooterTeam = 0;
			
			bool FoundIt = false;
			for(i=1;i<MAX_TEAMS;i++) {
				Handle PlayerH=GetPlayerHandle(i);
				if(PlayerH == RabbitShooter) {
					RabbitShooterWasHuman = true;
					RabbitShooterTeam = i;
					FoundIt = true;
					
#ifdef _DEBUG
					if(i != 1) {
						Trace(("What the heck?\n"));
					}
#endif
					
					Trace(("Rabbit shooter is human, team %d\n",i));
				}
			}

			if(!FoundIt)
				Trace(("Rabbit shooter isn't human, Rabbit %08X, shooter %08X. LastShooterTeam = %d, RabbitShooterTeam = %d\n",RabbitTarget,RabbitShooter,LastShooterTeam,RabbitShooterTeam));
		}

		// Have a known rabbit. Update scores for them, 1 point every 5 seconds
		if(((ElapsedGameTime % 50) == 0) && ((CountPlayers() > 1) || (NumAIUnits > 0)))
			AddScore(RabbitTarget,1); // Staying alive....

		if(!(ElapsedGameTime%10))
			ObjectifyRabbit();

	} // ExecuteRabbit

	// Race-specific execute stuff.
	void ExecuteRace(void)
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
								DoGameover(10.0f);
							}
								
						}
					}
			}
		} // ExecuteRace()

	void ExecuteWeenie(void)
	{
		int i;
		// Go over all humans first
		for(i=1;i<MAX_TEAMS;i++) {
			Handle p = GetPlayerHandle(i);
			if(p) {
				// self-fire doesn't count
				Handle h=GetWhoShotMe(p);
				if(h && (h != p))
					Damage(p,(1<<28)+1);
			}
		}

		for(i=0;i<NumAIUnits;i++) {
			Handle p = AICraft[i];
			if(p) {
				// self-fire doesn't count
				Handle h=GetWhoShotMe(p);
				if(h && (h != p))
					Damage(p,(1<<28)+1);
			}
		}

		for(i=0;i<NumVehiclesTracked;i++) {
			Handle p = VehicleHandles[i];
			if(p) {
				// self-fire doesn't count
				Handle h=GetWhoShotMe(p);
				if(h && (h != p))
					Damage(p,(1<<28)+1);
			}
		}
	}

	void ExecuteShipOnly(void)
	{
		int i;
		// Go over all humans first
		for(i=1;i<MAX_TEAMS;i++) {
			Handle p = GetPlayerHandle(i);
			if(p) {
				if(IsAliveAndPilot(p)) {
					// Make sure the 'spawn kill' doesn't get triggered.
					SpawnedAtTime[i] = - 4096;
					
					//					AddKills(p, -1); // Ouch. Don't do that!
					AddScore(p, -ScoreForKillingCraft); // Ouch. Don't do that!
					Damage(p,1<<28);

					// Did they just hop out, leaving that craft w/o a pilot? Nuke that craft too.
					Handle lastp = LastPlayerCraft[i];
					if(IsAround(lastp)) {
						lastp = LastPlayerCraft[i];
						if(!IsAliveAndPilot(lastp)) {
							Damage(LastPlayerCraft[i],1<<28);
						}
					}
				}
				else {
					LastPlayerCraft[i] = p;
				}
			}
		}
	} // ExecuteShipOnly
	

	// Called via execute, 1/10 of a second has elapsed. Update everything.
	void UpdateGameTime(void)
	{
		ElapsedGameTime++;

		// Are we in a time limited game?
		if(RemainingGameTime>0) {
			RemainingGameTime--;
			if(!(RemainingGameTime%10)) {
				// Convert tenth-of-second ticks to hour/minutes/seconds format.
				int Seconds = RemainingGameTime / 10;
				int Minutes = Seconds / 60;
				int Hours = Minutes / 60;
				// Lop seconds and minutes down to 0..59 once we've grabbed
				// non-remainder out.
				Seconds %= 60;
				Minutes %= 60;

				if(Hours)
					sprintf(TempMsgString,"Time Left %d:%02d:%02d\n",Hours,Minutes,Seconds);
				else
					sprintf(TempMsgString,"Time Left %d:%02d\n",Minutes,Seconds);
				SetTimerBox(TempMsgString);

				// Also print this out more visibly at important times....
				if(Hours == 0) {
					// Every 5 minutes down to 10 minutes, then every minute
					// thereafter.
					if((Seconds == 0) && ((Minutes <= 10) || (!(Minutes % 5))))
						AddToMessagesBox(TempMsgString);
					else {
						// Every 5 seconds when under a minute is remaining.
						if((Minutes == 0) && (!(Seconds % 5)))
							AddToMessagesBox(TempMsgString);
					}
				}
			}

			// Game over due to timeout?
			if(!RemainingGameTime) {
				NoteGameoverByTimelimit();
				DoGameover(10.0f);
			}

		}
		else { 
			// Infinite time game. Periodically update ingame clock.
			if(!(ElapsedGameTime%10)) {

				// Convert tenth-of-second ticks to hour/minutes/seconds format.
				int Seconds = ElapsedGameTime / 10;
				int Minutes = Seconds / 60;
				int Hours = Minutes / 60;
				// Lop seconds and minutes down to 0..59 once we've grabbed
				// non-remainder out.
				Seconds %= 60;
				Minutes %= 60;

				if(Hours)
					sprintf(TempMsgString,"Mission Time %d:%02d:%02d\n",Hours,Minutes,Seconds);
				else
					sprintf(TempMsgString,"Mission Time %d:%02d\n",Minutes,Seconds);
				SetTimerBox(TempMsgString);
			}
		}
	}

	void UpdateAIUnits()
	{
		int i;

		// Need to spawn in a new craft at the start of the game
		// (staggered every 5 seconds)
		const int InitialSpawnInFrequency = 5 * 10; // 10 ticks per second

		if(!(ElapsedGameTime % InitialSpawnInFrequency)) {
			if(NumAIUnits < MaxAIUnits) {
				SetupAI(NumAIUnits);
				NumAIUnits++;
			}
			else {
				for(i=0;i<NumAIUnits;i++) {
					if(AICraft[i] == 0) {
						SetupAI(i);
						break;
					}
				}
			}
		}

		// Periodically, update all the AI tasks. This is set to 3.2
		// seconds by default. It rotates thru all bots, one per tick.
		const float GameTime=((float)ElapsedGameTime) /10.0f;

		for(i=0;i<NumAIUnits;i++)
			if(((ElapsedGameTime + i) & 0x1F) == 0) {

				if(AILastWentForPowerup[i]) {
					Handle Target=AITargets[i];
					PowerupGotoTime[i]++;
					// Max of 15 seconds to pick up a powerup, then we go again
					if((!IsAlive(Target)) || (PowerupGotoTime[i] > 150) ||
						 (GetDistance(AICraft[i],AITargets[i]) < 5.0f)) {
						// Need to retarget.
						FindGoodAITarget(i);
					}
				}
				else { // combat mode, not going for powerups.

					bool Retarget=false;
					bool TargetIsAlive=IsAlive(AITargets[i]);
					Handle WhoLastShotMe=GetWhoShotMe(AICraft[i]);

				// AI check: if we're getting shot by someone, and our primary
				// target is not getting hit by us (or they don't exist), nail
				// them instead.
					if((WhoLastShotMe != 0) && ((!TargetIsAlive) ||
																			(GetWhoShotMe(AITargets[i]) != AICraft[i]))) {
						// Ignore anything close to friendly fire.
						if(!IsAlly(AICraft[i],WhoLastShotMe)) {
							// Short circuit: hit them instead.
							AITargets[i]=WhoLastShotMe;
							Attack(AICraft[i],AITargets[i]);
							break; // Skip all the rest of the targets
						}
					}

					// AI check: if our target has gone missing, need a retarget!
					if(!TargetIsAlive) {
						Retarget=true;
					}
				
					// Next AI check: if it's been a while since we got hit, find something else.
					if((!Retarget) && (GetLastEnemyShot(AICraft[i]) > (GameTime + 5.0f))) {
						Retarget=true;
					}

					// Need to retarget? Do so.
					if(Retarget)
						FindGoodAITarget(i);
					else
						Attack(AICraft[i],AITargets[i]);
				} // combat mode
			} // Time to recalculate this.
	} // UpdateAIUnits();

	void Execute(void)
		{
			int i;

			// Always ensure we did this
			if (!DidOneTimeInit)
				Init();

#if 0//def _DEBUG
			// AI testing...
			for(i=1;i<4;i++)
				AddHealth(GetPlayerHandle(i),500);
#endif

			if(DMIsRaceSubtype[MissionType]) 
				ExecuteRace();

			if(RabbitMode)
				ExecuteRabbit();

			if(WeenieMode)
				ExecuteWeenie();

			if(ShipOnlyMode)
				ExecuteShipOnly();

			// Do this as well...
			UpdateGameTime();

			if(MaxAIUnits)
				UpdateAIUnits();

			// Keep powerups going, etc
			PUPMgr::Execute();

			// Check to see if someone was flagged as flying, and if they've
			// landed, build a new craft for them
			for(i=0;i<MAX_TEAMS;i++)
				if(Flying[i]) {
					Handle PlayerH=GetPlayerHandle(i);
					if((PlayerH) && (!IsFlying(PlayerH))) {
						Flying[i]=false; // clear flag so we don't check until they're dead
						char *ODF=GetNextVehicleODF(i,true);
						Handle h=BuildEmptyCraftNear(PlayerH, ODF, i, RespawnMinRadiusAway, RespawnMaxRadiusAway);
						SetTeamNum(h,0); // flag as neutral so AI won't immediately hit it

						AddAndCullVehicles(h); // Clean things up if there are too many around

					}
				}

			// Mission scoring for KOH/CTF now done in main game, so we
			// don't need to do anything here

		}

	bool AddPlayer(DPID id, int Team, bool IsNewPlayer)
		{
			if (!DidOneTimeInit)
				Init();

			// Server does all building; client doesn't need to do anything
			if (IsNewPlayer) {
				Handle PlayerH=SetupPlayer(Team);
				SetAsUser(PlayerH,Team);
				AddPilotByHandle(PlayerH);
				SetNoScrapFlagByHandle(PlayerH);
			}

			return 1; // BOGUS: always assume successful
		}

	void DeletePlayer(DPID id)
		{
		}

	// Rebuilds pilot
	EjectKillRetCodes RespawnPilot(Handle DeadObjectHandle,int Team)
		{
			Vector Where; // Where they
			bool RespawnInVehicle=(GetRespawnInVehicle()) || (RabbitMode && (DeadObjectHandle == RabbitTarget));

			if(DMIsRaceSubtype[MissionType]) { // Race-- spawn back at last spawnpoint they were at.
				int LastSpawnAt=(NextRaceCheckpoint[Team]-1) & (MAX_CHECKPOINTS-1);
				Where.x=SpawnPointPos[3*LastSpawnAt+0];
				Where.y=SpawnPointPos[3*LastSpawnAt+1];
				Where.z=SpawnPointPos[3*LastSpawnAt+2];
			}
			else if((!IsTeamplayOn()) || (Team<1)) {
				Where=GetSafestSpawnpoint();
				// And randomize around the spawnpoint slightly so we'll
				// hopefully never spawn in two pilots in the same place
				Where=GetPositionNear(Where,AllyMinRadiusAway,AllyMaxRadiusAway);
			}
			else {
				// Place them back where originally created
				Where.x=TeamPos[3*Team+0];
				Where.y=TeamPos[3*Team+1];
				Where.z=TeamPos[3*Team+2];
				// And randomize around the spawnpoint slightly so we'll
				// hopefully never spawn in two pilots in the same place
				Where=GetPositionNear(Where,AllyMinRadiusAway,AllyMaxRadiusAway);
			}

			if((Team>0) && (Team<MAX_TEAMS))
				SpawnedAtTime[Team]=ElapsedGameTime; // Note when they spawned in.

			// Randomize starting position somewhat
			Where=GetPositionNear(Where,RespawnMinRadiusAway,RespawnMaxRadiusAway);

			if(!RespawnInVehicle)
				Where.y+=RespawnPilotHeight; // Bounce them in the air to prevent multi-kills

			Handle NewPerson;
			if(RespawnInVehicle) 
				NewPerson=BuildObject(GetNextVehicleODF(Team,true),Team,Where);
			else {
				char Race=GetRaceOfTeam(Team);
				NewPerson=BuildObject(GetInitialPlayerPilotODF(Race),Team,Where);
			}

			SetAsUser(NewPerson,Team);
			SetNoScrapFlagByHandle(NewPerson);

			AddPilotByHandle(NewPerson);
			SetRandomHeadingAngle(NewPerson);
			if(!RespawnInVehicle) 
				Flying[Team]=true; // build a craft when they land.

			// If on team 0 (dedicated server team), make this object gone from the world
			if(!Team)
				MakeInert(NewPerson);

			return DLLHandled; // Dead pilots get handled by DLL
		}

	EjectKillRetCodes DeadObject(int DeadObjectHandle, int KillersHandle, bool WasDeadPerson, bool WasDeadAI)
		{
			char ODFName[32];
			memset(ODFName,0,sizeof(ODFName)); // Do this *before*every* call like this
			IsOdf(DeadObjectHandle,ODFName);
//			Trace(("DeadObject(%08X...), odf %s\n",DeadObjectHandle,ODFName));

			// Rabbit mode, for non-rabbit players, special scoring. Normal
			// scoring for the rabbit below, as in other modes.
			bool KilledRabbit=false;
			bool UseRabbitScoring=false;
			bool WasRabbitShooter = (DeadObjectHandle == RabbitShooter);
			if((RabbitMode) && (KillersHandle != RabbitTarget)) {
				UseRabbitScoring = true;
				KilledRabbit = (DeadObjectHandle == RabbitTarget);
				if(KilledRabbit) {
					// Clear the objective set on them...
					SetObjectiveOff(RabbitTarget);

					// See if the rabbit's last shooter is still alive. If so,
					// make them the new target asap. Else, the next
					// ExecuteRabbit ought to pick it up.
					Handle RabbitH=KillersHandle;
					if(IsAlive(RabbitH)) 
						SetNewRabbit(RabbitH); // Update for everyone
					else {
						RabbitH=RabbitShooter;
						if(IsAlive(RabbitH)) 
							SetNewRabbit(RabbitH); // Update for everyone
					}
				}
				else {
					Trace(("Killed Object wasn't rabbit(%08X)\n",RabbitTarget));
				}
			} // Rabbit mode tweaks
			
			// Get team number of who got waxed.
			int DeadTeam=GetTeamNum(DeadObjectHandle);
			bool IsSpawnKill=false;
			// Flip scoring if this is a spawn kill.
			int SpawnKillMultiplier=1;
			bool KillerIsAI=!IsPlayer(KillersHandle);

			// Give positive or negative points to killer, depending on
			// whether they killed enemy or ally

			// Spawnkill is a non-suicide, on a human by another human.
			if((DeadObjectHandle != KillersHandle) && 
				 (DeadTeam > 0) && (DeadTeam < MAX_TEAMS) && (SpawnedAtTime[DeadTeam] > 0)) {
				IsSpawnKill = (ElapsedGameTime - SpawnedAtTime[DeadTeam]) < MaxSpawnKillTime;
			}

			if((UseRabbitScoring) && (!KilledRabbit)) {
				SpawnKillMultiplier=-1; // Force the score down!
				sprintf(TempMsgString,"%s killed the wrong target, %s\n",
								GetPlayerName(KillersHandle),GetPlayerName(DeadObjectHandle));
				AddToMessagesBox(TempMsgString);
			}
			else if((UseRabbitScoring) && (KilledRabbit)) {
				SpawnKillMultiplier=-1; // Force the score down!
				sprintf(TempMsgString,"Rabbit kill by %s on %s\n",
								GetPlayerName(KillersHandle),GetPlayerName(DeadObjectHandle));
				AddToMessagesBox(TempMsgString);
			}
			else if(IsSpawnKill) {
				SpawnKillMultiplier=-1;
				sprintf(TempMsgString,"Spawn kill by %s on %s\n",
								GetPlayerName(KillersHandle),GetPlayerName(DeadObjectHandle));
				AddToMessagesBox(TempMsgString);
			}

			if((DeadObjectHandle != KillersHandle) && (!IsAlly(DeadObjectHandle,KillersHandle))) {
				// Killed enemy...
				if((!WasDeadAI) || (KillForAIKill))
					AddKills(KillersHandle,1*SpawnKillMultiplier); // Give them a kill

				if((!WasDeadAI) || (PointsForAIKill)) {
					if(WasDeadPerson)
						AddScore(KillersHandle,ScoreForKillingPerson*SpawnKillMultiplier);
					else
						AddScore(KillersHandle,ScoreForKillingCraft*SpawnKillMultiplier);
				}
			}
			else {
				if((!WasDeadAI) || (KillForAIKill))
					AddKills(KillersHandle,-1*SpawnKillMultiplier); // Suicide or teamkill counts as -1 kill

				if((UseRabbitScoring) && (!KilledRabbit))
					SpawnKillMultiplier = 0; // no deaths count here...
				if((!WasDeadAI) || (PointsForAIKill)) {
					if(WasDeadPerson)
						AddScore(KillersHandle,-ScoreForKillingPerson*SpawnKillMultiplier);
					else
						AddScore(KillersHandle,-ScoreForKillingCraft*SpawnKillMultiplier);
				}
			}
			
			if(!WasDeadAI) {
				if((UseRabbitScoring) && (!KilledRabbit))
					SpawnKillMultiplier = 0; // no deaths count here...

				// Give points to killee-- this always increases
				AddDeaths(DeadObjectHandle,1*SpawnKillMultiplier);
				if(WasDeadPerson)
					AddScore(DeadObjectHandle,ScoreForDyingAsPerson*SpawnKillMultiplier);
				else
					AddScore(DeadObjectHandle,ScoreForDyingAsCraft*SpawnKillMultiplier);

				// Neener neener!
				if((KillerIsAI) && (NumAIUnits > 0))
					DoTaunt(TAUNTS_HumanShipDestroyed);
			}

			// Check to see if we have a KillLimit winner
			if((KillLimit) && (GetKills(KillersHandle)>=KillLimit)) {
				NoteGameoverByKillLimit(KillersHandle);
				DoGameover(10.0f);
			}

			// Get team number of who got waxed.
			if(DeadTeam==0)
				return DoEjectPilot; // Someone on neutral team always gets default behavior

			if(WasDeadAI) {
				int i;
				bool FoundAI=false;

				for(i=0;i<NumAIUnits;i++) {
					if(DeadObjectHandle == AICraft[i]) {
						SetupAI(i); // Respawn them asap.
						FoundAI=true;
						if(WasRabbitShooter)
							RabbitShooter = AICraft[i];
					}
				}

				if(FoundAI) {
					return DLLHandled;
				}
				else {
#ifdef _DEBUG
					AddToMessagesBox("AI Unit not found... ?");
					Trace(("AI Unit not found... ???\n"));
#endif
					return DLLHandled;
					return DoEjectPilot;
				}

			}
			else { // Not DeadAI, i.e. a human!

				// For a player-piloted craft, always respawn a new craft;
				// respawn pilot if needed as well.
				if((WasDeadPerson) || (RabbitMode && KilledRabbit)) {
					return RespawnPilot(DeadObjectHandle,DeadTeam);
				}
				else {
					// Don't build anything for them until they land.
					Flying[DeadTeam]=true;
					return DoEjectPilot;
				}
			}
		}

	EjectKillRetCodes PlayerEjected(Handle DeadObjectHandle)
		{
			bool WasDeadAI=!IsPlayer(DeadObjectHandle);

			int DeadTeam=GetTeamNum(DeadObjectHandle);
			if(DeadTeam==0)
				return DLLHandled; // Invalid team. Do nothing

			// Update Deaths, Kills, Score for this player
			AddDeaths(DeadObjectHandle,1);
			AddKills(DeadObjectHandle,-1);
			AddScore(DeadObjectHandle,ScoreForDyingAsCraft-ScoreForKillingCraft);

			if(GetCanEject()) { // Flags saying if they can eject or not
				Flying[DeadTeam]=true; // They're flying; create craft when they land
				return DoEjectPilot; 
			}
			else {
				// Can't eject, so put back at base by forcing a insta-kill as pilot
				return DeadObject(DeadObjectHandle,DeadObjectHandle,true,WasDeadAI);
			}
		}

	EjectKillRetCodes ObjectKilled(int DeadObjectHandle, int KillersHandle)
		{
			bool WasDeadAI=!IsPlayer(DeadObjectHandle);

			// We don't care about dead craft, only dead pilots, and also only
			// care about things in the lockstep world
			if(GetCurWorld() != 0) {
				return DoEjectPilot;
			}

			bool WasDeadPerson=IsPerson(DeadObjectHandle);
			if(GetRespawnInVehicle()) // CTF-- force a "kill" back to base
				WasDeadPerson=true;

			return DeadObject(DeadObjectHandle,KillersHandle,WasDeadPerson,WasDeadAI);
		}

	EjectKillRetCodes ObjectSniped(int DeadObjectHandle, int KillersHandle)
		{
			bool WasDeadAI=!IsPlayer(DeadObjectHandle);

			// We don't care about dead craft, only dead pilots, and also only
			// care about things in the lockstep world
			if(GetCurWorld() != 0) {
				return DoRespawnSafest;
			}

			// Dead person means we must always respawn a new person
			return DeadObject(DeadObjectHandle,KillersHandle,true,WasDeadAI);
		}

	bool Load(bool missionSave)
		{
			// Always do this to hook up clients with the taunt engine as well.
			InitTaunts(&ElapsedGameTime,&LastTauntPrintedAt,"Bots");

			// Do this for everyone as well.
			ClearObjectives();
			AddObjective("mpobjective_dm.otf", WHITE, -1.0f); // negative time means don't change display to show it

			if (missionSave) {
				int i;

				// init bools
				if((b_array) && (b_count))
					for (i = 0; i < b_count; i++)
						b_array[i] = false;

				// init floats
				if((f_array) && (f_count))
					for (i = 0; i < f_count; i++)
						f_array[i] = 0.0f;

				// init handles
				if((h_array) && (h_count))
					for (i = 0; i < h_count; i++)
						h_array[i] = 0;

				// init ints
				if((i_array) && (i_count))
					for (i = 0; i < i_count; i++)
						i_array[i] = 0;

				return true;
			}

			bool ret = true;

			// bools
			if (b_array != NULL)
				ret=ret && Read(b_array, b_count);

			// floats
			if (f_array != NULL)
				ret=ret && Read(f_array, f_count);

			// Handles
			if (h_array != NULL)
				ret=ret && Read(h_array, h_count);

			// ints
			if (i_array != NULL)
				ret=ret && Read(i_array, i_count);

			PUPMgr::Load(missionSave);
			return ret;
		}

	bool PostLoad(bool missionSave)
		{
			if (missionSave)
				return true;

			bool ret = true;

			ConvertHandles(h_array, h_count);

			ret = ret && PUPMgr::PostLoad(missionSave);

			if (DMIsRaceSubtype[MissionType]) {
				for(int i=0;i<MAX_TEAMS;i++) {
					SpawnPointHandles[i]=GetSpawnpointHandle(i);
					_ASSERTE(SpawnPointHandles[i]);
					Vector V=GetSpawnpoint(i);
					SpawnPointPos[3*i+0]=V.x;
					SpawnPointPos[3*i+1]=V.y;
					SpawnPointPos[3*i+2]=V.z;
				}
			}

			if(RabbitMode) {
				// Clear, 
				Handle OrigRabbit = RabbitTarget;
				SetNewRabbit(0); // Clear.
				SetNewRabbit(OrigRabbit); // re-aim everyone
			}

			// ret = ret && PUPMgr::PostLoad(missionSave);
			return ret;
		}

	bool Save(bool missionSave)
		{
			if (missionSave)
				return true;

			bool ret = true;

			// bools
			if (b_array != NULL)
				ret=ret && Write(b_array, b_count);

			// floats
			if (f_array != NULL)
				ret=ret && Write(f_array, f_count);

			// Handles
			if (h_array != NULL)
				ret=ret && Write(h_array, h_count);

			// ints
			if (i_array != NULL)
				ret=ret && Write(i_array, i_count);

			ret=ret && PUPMgr::Save(missionSave);

			return ret;
		}
};

DLLBase *BuildMission(void)
{
	return new Deathmatch01;
}

