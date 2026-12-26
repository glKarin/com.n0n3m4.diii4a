#include "../../idlib/precompiled.h"
#pragma hdrstop

#include "Game_local.h"
#include "ObjectiveBeacon.h"

/*
===============================================================================

	idTarget_ObjectiveBeacon

	target_objectivebeacon marks where an objective physically is. Activating a
	beacon makes it the current one, the anchor for the objective compass. The
	expansion's HUD compass was never finished (its q4xhud.gui windows are
	commented out and the shipped game code never read the beacon), so this
	records the beacon for a compass to use and changes nothing on screen.

===============================================================================
*/

CLASS_DECLARATION( idTarget, idTarget_ObjectiveBeacon )
	EVENT( EV_Activate,		idTarget_ObjectiveBeacon::Event_Activate )
END_CLASS

/*
================
idTarget_ObjectiveBeacon::idTarget_ObjectiveBeacon
================
*/
idTarget_ObjectiveBeacon::idTarget_ObjectiveBeacon( void ) {
}

#define OBJECTIVE_BEACON_TEXT GetName() // "Objective Beacon"
#define OBJECTIVE_BEACON_MIN_DISTANCE 2 // meter

void idTarget_ObjectiveBeacon::ShowText(int distance, float scale) const
{
	const char *loc = OBJECTIVE_BEACON_TEXT;
	idLocationEntity *ent = gameLocal.LocationForPoint(GetPhysics()->GetOrigin());
	if (ent)
	{
		const char *text = ent->GetLocation();
		if (text && text[0])
			loc = text;
	}

	const char *text;
	if(distance < 0)
		text = va("%s", loc);
	else
		text = va("%s\n%dm", loc, distance);

	idPlayer *player = gameLocal.GetLocalPlayer();
	gameRenderWorld->DrawText( text, GetPhysics()->GetOrigin(), scale, colorWhite, player ? player->viewAngles.ToMat3() : GetPhysics()->GetAxis().Transpose(), 1 );
}

void idTarget_ObjectiveBeacon::Check(void)
{
	float scale = 0.25f;
	int distance = -1;
	idPlayer *player = gameLocal.GetLocalPlayer();

	if (player)
	{
		float dist = GetPhysics()->GetOrigin().Dist(player->GetPhysics()->GetOrigin());
		scale = Max(0.25f, dist / 1000.0f);
		distance = idMath::FtoiFast(dist * 0.0254f/* DOOM_TO_METERS, but not defined in q4sdk */);
	}

	if(distance > OBJECTIVE_BEACON_MIN_DISTANCE || distance < 0)
		ShowText(distance, scale);
	else
		PostEventMS(&EV_Remove, 0);
}

/*
================
idTarget_ObjectiveBeacon::Think
================
*/
void idTarget_ObjectiveBeacon::Think( void ) {
	if ( thinkFlags & TH_THINK ) {
		Check();
	} else {
		BecomeInactive( TH_ALL );
	}
}

/*
================
idTarget_ObjectiveBeacon::Think
================
*/
void idTarget_ObjectiveBeacon::ClientPredictionThink( void ) {
	if ( thinkFlags & TH_THINK ) {
		Check();
	} else {
		BecomeInactive( TH_ALL );
	}
}

idEntityPtr<idEntity> idTarget_ObjectiveBeacon::current;

/*
================
idTarget_ObjectiveBeacon::GetCurrent
================
*/
idTarget_ObjectiveBeacon *idTarget_ObjectiveBeacon::GetCurrent( void ) {
	idEntity *ent = current.GetEntity();
	if ( ent == NULL || !ent->IsType( idTarget_ObjectiveBeacon::GetClassType() ) ) {
		return NULL;
	}
	return static_cast<idTarget_ObjectiveBeacon *>( ent );
}

/*
================
idTarget_ObjectiveBeacon::Event_Activate
================
*/
void idTarget_ObjectiveBeacon::Event_Activate( idEntity *activator ) {
	current = this;
	if ( g_debugTriggers.GetBool() ) {
		gameLocal.Printf( "%d: objective beacon '%s' is now current\n", gameLocal.framenum, GetName() );
	}
	BecomeActive(TH_THINK);
}
