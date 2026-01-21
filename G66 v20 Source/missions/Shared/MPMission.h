#include "..\..\source\fun3d\ScriptUtils.h"

#include <crtdbg.h>
#include <stdlib.h>
#include <memory.h>

#pragma warning (disable : 4514) //unreferenced inline/local function has been removed
#pragma warning (disable : 4100) //unreferenced formal parameter
#pragma warning (disable : 4127)	// conditional expression is constant -- NEEDED FOR _ASSERTE

#define DPID_UNKNOWN		0xFFFFFFFF

#include "..\Shared\DLLBase.h"

// How far away a new craft will be from the old one
const float RespawnMinRadiusAway=15.0f;
const float RespawnMaxRadiusAway=20.0f;

// How far allies will be from the commander's position
const float AllyMinRadiusAway=30.0f;
const float AllyMaxRadiusAway=60.0f;

class MPMission : public DLLBase {

public:
	// Constructor
	MPMission(void);

	// Set of virtual functions mirroring misnExport structure.
	virtual void InitialSetup(void);
	virtual bool Save(bool missionSave);
	virtual bool Load(bool missionSave);
	virtual bool PostLoad(bool missionSave);
	virtual void AddObject(Handle h);
	virtual void DeleteObject(Handle h);
	virtual void Execute(void);
	virtual void PostRun(void);
	virtual bool AddPlayer(DPID id, int Team, bool ShouldCreateThem);
	virtual void DeletePlayer(DPID id);
	virtual EjectKillRetCodes PlayerEjected(Handle DeadObjectHandle);
	virtual EjectKillRetCodes ObjectKilled(int DeadObjectHandle,int KillersHandle);
	virtual EjectKillRetCodes ObjectSniped(int DeadObjectHandle,int KillersHandle);
	virtual char *GetNextRandomVehicleODF(int Team);
	virtual void SetWorld(int nextWorld);
	virtual void ProcessCommand(unsigned long crc);
	virtual void SetRandomSeed(unsigned long seed);
	virtual void Setup(void);

	// And utility functions that can be overridden by extension

	// Returns true if players can eject (or bail out) of their vehicles
	// depending on the game type, false if they should be killed when
	// they try and do so.
	virtual bool GetCanEject(void);

	// Returns true if players shouldn't be respawned as a pilot, but in
	// a piloted vehicle instead, i.e. a snowspeeder.
	virtual bool GetRespawnInVehicle(void);

	// Given a race identifier, get the flag odf back
	virtual char *GetInitialFlagODF(char Race);

	// Given a race identifier, get the pilot odf back
	virtual char *GetInitialPlayerPilotODF(char Race);

	// For a given team number, and a flag allowing randomization (subject
	// to RandomizeType set from shell), returns an appropriate vehicle
	// for the player
	virtual char *GetNextVehicleODF(int TeamNum, bool Randomize);

	// Sets up the side's commander's extra vehicles, such a recycler or
	// more. Does *not* create the player vehicle for them,
	// however. [That's to be done in SetupPlayer.] Safe to be called
	// multiple times for each player on that team. 
	//
	// If Teamplay is off, this function is called once per player.
	//
	// If Teamplay is on, this function is called only on the
	// _defensive_ team number for an alliance. 
	virtual void SetupTeam(int Team);

	// Sets up a player on the specified team, doing all necessary
	// work-- building a craft, etc.  This also calls SetupTeam to build
	// anything for the team alliance or anything else that's
	// needed. Returns the handle to the object built for this player
	virtual Handle SetupPlayer(int Team);

	// Rebuilds pilot for the specified team
	EjectKillRetCodes RespawnPilot(Handle DeadObjectHandle,int Team);

	// Subfunction of DeadObject-- gives the default # of
	// kills/deaths/scores for the specified type of kill
	virtual void UpdateKillsDeathsScores(int DeadObjectHandle, int KillersHandle, bool WasDeadPerson);

	// An object has been killed. Give points as appropriate, respawn as needed
	virtual EjectKillRetCodes DeadObject(int DeadObjectHandle, int KillersHandle, bool WasDeadPerson);

	// Do any initial setup needed
	virtual void Init(void);

	bool *b_array;
	int b_count;

	float *f_array;
	int f_count;

	int *h_array;
	int h_count;

	int *i_array;
	int i_count;

private:

	// # of vehicles we track for culling to keep the map cleared
#define  MAX_VEHICLES_TRACKED ((MAX_TEAMS)+(MAX_TEAMS>>1))

	int MPi_first,
		TotalGameTime,
		ElapsedGameTime,
		CurrentGameTime,
		KillLimit, // As specified from the shell
		MissionType,
		RespawnType,
		NumVehiclesTracked, 
		
		// Variables used during racing
		NextRaceCheckpoint[MAX_TEAMS],
		TotalCheckpointsCompleted[MAX_TEAMS],
		LastTeamInLead,
		TotalRaceLaps,
		// End of race varbs
		MPi_last;

	bool
	MPb_first,
		DidOneTimeInit,
		firstTime, gameWon, tugBuilt,
		Flying[MAX_TEAMS], // Flag saying we need to keep track of a specific player to build a craft when they land
		TeamIsSetUp[MAX_TEAMS],
		DMSetup,
		RaceIsSetup,
		MPb_last;

	float
	MPf_first,
		TeamPos[3*(MAX_TEAMS+1)], // Where they started out, used in respawning
		SpawnPointPos[3*(MAX_TEAMS+1)], // Used during race
		MPf_last;

	Handle
	MPh_first,
		flag1, flag2, carrier1, carrier2, base1, base2,
		VehicleHandles[MAX_VEHICLES_TRACKED],
		SpawnPointHandles[MAX_TEAMS], // Used during race
		tug, dustoff,
		MPh_last;

	bool *MPb_array;
	int MPb_count;

	float *MPf_array;
	int MPf_count;

	int *MPh_array;
	int MPh_count;

	int *MPi_array;
	int MPi_count;

	// And some private internal functions

	// Objectifies the proper enemy stuff for starwars, depending on
	// local player's team
	void StarwarsObjectifyEnemy(void);

	// While racing, flags the appropriately 'next' spawnpoint as the
	// objective
	void ObjectifyRacePoint(void);

	// Race-specific execute stuff-- tracks players as they reach checkpoints, etc
	void ExecuteRace(void);
	// Starwars specific execute stuff-- victory conditions, etc.
	void ExecuteStarWars(void);

	// Called via execute, 1/10 of a second has elapsed. Update printed messages
	void UpdateGameTime(void);

	// Adds a vehicle to the tracking list, and kills the oldest
	// unpiloted one if there are too many floating around
	void AddAndCullVehicles(Handle NewCraft);
	// Removes entry #i from the list, shuffles rest down. If
	// ShouldKill, the craft forcibly removed first
	void DeleteTrackedVehicle(int i,bool ShouldKill);

};

// Function to create a new instance of your mission class. Must be present in project
DLLBase *BuildMission(void);
