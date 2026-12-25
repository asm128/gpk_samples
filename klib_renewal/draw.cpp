#include "draw.h"
#include "credits.h"
#include "tactical_draw.h"
#include "Agent_helper.h"
#include "klib_timer.h"

using namespace klib;

static	void	drawIntro					(SGame& instanceGame);

void			klib::printMultipageHelp	(::gpk::sc_t* targetASCII, ::gpk::u2_t targetWidth, ::gpk::u2_t targetHeight, ::gpk::u2_t currentPage, ::gpk::u2_t pageCount, ::gpk::u2_t posXOffset)					{
	static const ::gpk::vcs			textToShow[3]										=
		{	"Page down: Next page."
		,	"Page up: Previous page."
		,	"Page up: Previous page. Page down: Next page"
		};
	::gpk::vcs						selectedText;
		 if(currentPage == 0)							selectedText										= textToShow[0];
	else if(currentPage == (pageCount-1))				selectedText										= textToShow[1];
	else												selectedText										= textToShow[2];
	::klib::lineToRect(targetASCII, targetWidth, targetHeight, (::gpk::s2_t)targetHeight-MENU_ROFFSET+1, posXOffset, ::klib::SCREEN_CENTER, selectedText.begin());
}

// Currently what this function is lacking is the ability to receive negative offsets.
template<typename _tCell>
void										blitGrid						(::gpk::grid<_tCell> source, ::gpk::s2_t offsetY, ::gpk::u2_t offsetX, _tCell * target, ::gpk::uP_t targetWidth, ::gpk::uP_t targetHeight, ::gpk::s2_t rowPitch=-1)	{
	::gpk::uP_t											actualWidth						= ::gpk::min(source.metrics().x, ::gpk::max(0U, (::gpk::u2_t)targetWidth - offsetX));
	if(rowPitch < 0)
		rowPitch									= (::gpk::s2_t)targetWidth;
	for(::gpk::s2_t z = 0, maxZ = (::gpk::s2_t)::gpk::min(source.metrics().y, (::gpk::u2_t)targetHeight - offsetY); z < maxZ; ++z) {
		if( (offsetY+z) < 0 )
			continue;
		memcpy(&target[(offsetY+z)*rowPitch+offsetX], &source[z][0], actualWidth);
	}
}

static	void											drawSnowBackground							(::klib::SWeightedDisplay & display, ::gpk::f3_t lastTimeSeconds, ::gpk::u2_t disturbance = 1 )																							{
	::gpk::s2_t														displayWidth								= (::gpk::s2_t)display.Screen.metrics().x;
	//int32_t														displayDepth								= (int32_t)display.Depth;

	for(::gpk::s2_t x=0; x<displayWidth; ++x)
		if(display.DisplayWeights[0][x] == 0)  {
			if( 0 == (rand()%200) && x % 2) {
				display.Screen.Color		[0][x]						= (::gpk::noise1D((::gpk::u2_t)(lastTimeSeconds*10000+x), disturbance) > 0.0) ? '.' : (::gpk::noise1D((::gpk::u2_t)(lastTimeSeconds*10000-x*x), disturbance) > 0.0) ? 15 : ',';
				display.DisplayWeights		[0][x]						= .00001f;
				display.Speed				[0][x]						= rand()*.001f;
				display.SpeedTarget			[0][x]						= rand()*.001f;
				display.Screen.DepthStencil	[0][x]						= (::gpk::noise1D((::gpk::u2_t)(lastTimeSeconds*10000-x), disturbance) > 0.0) ? ::klib::ASCII_COLOR_INDEX_CYAN : ::klib::ASCII_COLOR_INDEX_WHITE;
			}
		}

	for(::gpk::u2_t z=0; z<display.Screen.metrics().y - 2; ++z)
	for(::gpk::u2_t x=0; x<display.Screen.metrics().x; ++x) {
		if(display.DisplayWeights[z][x] == 0)
			continue;

		display.DisplayWeights[z][x]						+= (::gpk::f2_t)(lastTimeSeconds * display.Speed[z][x]);

		if(display.Speed[z][x] < display.SpeedTarget[z][x])
			display.Speed[z][x]								+= (::gpk::f2_t)((display.Speed[z][x]*lastTimeSeconds*lastTimeSeconds));//*.1f;
		else
			display.Speed[z][x]								-= (::gpk::f2_t)((display.Speed[z][x]*lastTimeSeconds*lastTimeSeconds));//*.1f;
	}

	for(::gpk::u2_t z=0; z<display.Screen.metrics().y - 2; ++z)
	for(::gpk::u2_t x=0; x<display.Screen.metrics().x; ++x) {
		if(display.DisplayWeights[z][x] == 0)
			continue;

		if(display.DisplayWeights[z][x] > 1.0) {
			::gpk::s2_t															randX										= (rand()%2) ? rand()%(1+disturbance*2)-disturbance : 0;
			::gpk::s2_t														xpos										= ::gpk::max(::gpk::min((::gpk::s2_t)x+randX, displayWidth-1), 0);
			display.Screen.Color		[z + 1][xpos]				= display.Screen.Color	[z][x];
			display.Speed				[z + 1][xpos]				= display.Speed			[z][x];
			display.Screen.DepthStencil	[z + 1][xpos]				= (::gpk::noise1D((::gpk::u2_t)(lastTimeSeconds*10000+x), disturbance) > 0.0) ? ::klib::ASCII_COLOR_INDEX_CYAN : ::klib::ASCII_COLOR_INDEX_WHITE;
			//display.Screen.DepthStencil	[z + 1][xpos]				= display.Screen.DepthStencil[z][x];
			display.DisplayWeights		[z + 1][xpos]				= 0.0001f;
			display.SpeedTarget			[z + 1][xpos]				= (::gpk::f2_t)((rand()%5000))*0.001f+0.001f;
			display.Screen.Color		[z][x]						= ' ';
			display.DisplayWeights		[z][x]						= 0;
			display.Speed				[z][x]						= 0;
			display.SpeedTarget			[z][x]						= 0;
			display.Screen.DepthStencil	[z][x]						= ::klib::ASCII_COLOR_INDEX_WHITE;
		}
	}

}


void													klib::drawFireBackground					( ::klib::SWeightedDisplay& display, ::gpk::f3_t lastTimeSeconds, ::gpk::u2_t disturbance, ::gpk::u2_t disappearChanceDivisor, ::gpk::b8_t bReverse, ::gpk::b8_t bDontSlowdown)			{
	::gpk::u2_t													displayWidth								= (::gpk::s2_t)display.Screen.metrics().x;
	::gpk::u2_t													displayDepth								= (::gpk::s2_t)display.Screen.metrics().y;

	::gpk::u2_t													firstRow									= bReverse ? 0 : displayDepth - 1;
	::gpk::u2_t													lastRow										= bReverse ? displayDepth - 1 : 0;
	::gpk::u3_t													seed										= (::gpk::u3_t)(disturbance+lastTimeSeconds*100000*(1+(rand()%100)));
	::gpk::u2_t													randBase									= (::gpk::u2_t)(lastTimeSeconds*(disturbance+654)*100000			);
	for(::gpk::u2_t x = 0; x<displayWidth; ++x)
		if(display.DisplayWeights[firstRow][x] == 0) {
			if( 0 == (rand()%4) ) {
				display.Screen.Color		[firstRow][x]			=  (::gpk::noise1D(randBase+x, seed+1203) > 0.0) ? '.' :  (::gpk::noise1D(randBase + 1 + x * x, seed+1235) > 0.0) ? '|' : ',';
				display.DisplayWeights		[firstRow][x]			= .00001f;
				display.Speed				[firstRow][x]			= rand()*.001f+0.001f;
				display.SpeedTarget			[firstRow][x]			= rand()*.0009f+0.001f;
				display.Screen.DepthStencil	[firstRow][x]			= bReverse ? ((::gpk::noise1D(randBase+321+x, seed+91423) > 0.0)? ::klib::ASCII_COLOR_INDEX_CYAN : ::klib::ASCII_COLOR_INDEX_BLUE) :  (::gpk::noise1D(randBase+32+x, seed<<1) > 0.0) ? ::klib::ASCII_COLOR_INDEX_RED : (::gpk::noise1D(randBase+987429654+x, seed+98234) > 0.0) ? ::klib::ASCII_COLOR_INDEX_ORANGE : ::klib::ASCII_COLOR_INDEX_DARKYELLOW;
			}}

	for(::gpk::u2_t z = 0; z < displayDepth; ++z)
	for(::gpk::u2_t x = 0; x < displayWidth; ++x) {
		if(lastRow == z) {
			display.Screen.Color	[lastRow][x]				= ' ';
			display.DisplayWeights	[lastRow][x]				= 0;
			display.Speed			[lastRow][x]				= 0;
			display.SpeedTarget		[lastRow][x]				= 0;
		}
		if(display.Screen.Color[z][x] == ' ')
			continue;

		display.DisplayWeights[z][x]						+= (::gpk::f2_t)(lastTimeSeconds*display.Speed[z][x]);

		if(display.Speed[z][x] < display.SpeedTarget[z][x])
			display.Speed[z][x] += (::gpk::f2_t)(display.Speed[z][x]*lastTimeSeconds);
		else
			display.Speed[z][x] -= (::gpk::f2_t)(display.Speed[z][x]*lastTimeSeconds);
	}

	for(::gpk::u2_t z = 0, maxZ = displayDepth; z < maxZ; z ++)
		for(::gpk::u2_t x=0; x<displayWidth; ++x) {
			if(display.Screen.Color[z][x] == ' ')
				continue;

			if(display.DisplayWeights[z][x] > 1.0) {
				::gpk::s2_t randX = ((::gpk::noise1D(randBase + x + z * displayWidth), seed+544) > 0.0) ? rand()%(1+disturbance*2)-disturbance : 0;
				::gpk::s2_t xpos = ::gpk::min(x + randX, displayWidth - 1);
				::gpk::s2_t zpos = bReverse ? z+1 : z-1;

				if((rand()%disappearChanceDivisor) == 0) {
					display.Screen			[zpos][xpos] = ' ';
					display.DisplayWeights	[zpos][xpos] = 0;
				}
				else {
					if(('|' == display.Screen		[z][x]) && z < (displayDepth / 5 * 4)) {
						display.Screen				[zpos][xpos] = '.';
						display.Screen.DepthStencil	[zpos][xpos] = ((bReverse) || (::gpk::noiseNormal1D(x, seed<<2) < 0.0)) ? ::klib::ASCII_COLOR_INDEX_DARKGREY : ::klib::ASCII_COLOR_INDEX_YELLOW;
					}
					else if( bReverse && z > (displayDepth / 5)) {
						display.Screen				[zpos][xpos] = '|';
						display.Screen.DepthStencil	[zpos][xpos] = ::klib::ASCII_COLOR_INDEX_CYAN;
					}
					else {
						display.Screen				[zpos][xpos]	= display.Screen[z][x];
						display.Screen.DepthStencil	[zpos][xpos]	= display.Screen.DepthStencil[z][x];
					}

					display.DisplayWeights	[zpos][xpos]	= 0.00001f;
					display.Speed			[zpos][xpos]	= display.Speed[z][x];
					display.SpeedTarget		[zpos][xpos]	= (::gpk::f2_t)::gpk::noiseNormal1D(x, seed)*50.0f;
					if(bDontSlowdown)
						display.SpeedTarget	[zpos][xpos]	*= ((bReverse ? displayDepth - z : z ) * 2 / (::gpk::f2_t)displayDepth);
					display.SpeedTarget		[zpos][xpos]	+= 0.001f;
				}

				display.Screen				[z][x]	= ' ';
				display.DisplayWeights		[z][x]	= 0;
				display.Speed				[z][x]	= 0;
				display.SpeedTarget			[z][x]	= 0;
				display.Screen.DepthStencil	[z][x]	= ::klib::ASCII_COLOR_INDEX_WHITE;
			}
		}
}

void drawRainBackground( ::klib::SWeightedDisplay& display, ::gpk::f3_t lastTimeSeconds ) {
	for(::gpk::u2_t i=0; i<display.Screen.metrics().x; ++i)
		if(rand()%2)
			display.Screen[display.Screen.metrics().y - 1][i]	= (rand()%2) ? '.' : '|';
	return drawFireBackground( display, lastTimeSeconds*1.5, 0, 20, true, false );
}

template<typename _tCell>
void										drawDisplay						(::gpk::grid<_tCell> source, ::gpk::u2_t offsetY, ::gpk::u2_t offsetX, ::klib::SASCIITarget & asciiTarget)	{ ::blitGrid(source, offsetY, offsetX, (_tCell*)asciiTarget.Characters.begin(), asciiTarget.Characters.metrics().x, asciiTarget.Characters.metrics().y); }
static void									drawStateBackground				( SGame& instanceGame )																						{
	switch(instanceGame.State.State) {
	case	GAME_STATE_MENU_MAIN		:	drawIntro(instanceGame);																	; break;
	case	GAME_STATE_CREDITS			:	//drawSnowBackground(instanceGame.GlobalDisplay, instanceGame.FrameTimer.LastTimeSeconds);	; break;
	case	GAME_STATE_MEMORIAL			:	drawSnowBackground(instanceGame.GlobalDisplay, instanceGame.FrameTimer.LastTimeSeconds);	; break;
	case	GAME_STATE_MENU_SQUAD_SETUP	:	//drawRainBackground(instanceGame.GlobalDisplay, instanceGame.FrameTimer.LastTimeSeconds);	; break;
	case	GAME_STATE_MENU_EQUIPMENT	:	drawRainBackground(instanceGame.GlobalDisplay, instanceGame.FrameTimer.LastTimeSeconds);	; break;
	}
}

static	SGameState							drawMemorial			(::gpk::sc_t* display, ::gpk::u2_t width, ::gpk::u2_t depth, ::gpk::u1_t* textAttributes, ::gpk::f3_t lastFrameTime, const ::gpk::array_obj<CDeadCharacter>& namesMemorial, const SGameState& returnValue) {
	static ::gpk::f3_t									offset					= (::gpk::f3_t)depth;
	::gpk::s2_t											curLine					= (::gpk::s2_t)offset;
	static ::gpk::s2_t									maxDifference			= curLine;
	const ::gpk::s2_t									curDifference			= curLine;
	const ::gpk::f3_t									bbHeight				= (::gpk::f3_t)depth;

	for(::gpk::u2_t i=0, memorialLines = namesMemorial.size(); i < memorialLines && curLine < bbHeight; ++i) {
		::gpk::sc_t bufferMoneyEarned		[32]	= {};
		::gpk::sc_t bufferMoneySpent		[32]	= {};
		::gpk::sc_t bufferDamageDealt		[32]	= {};
		::gpk::sc_t bufferDamageTaken		[32]	= {};
		::gpk::sc_t bufferTurnsPlayed		[32]	= {};
		::gpk::sc_t bufferBattlesWon		[32]	= {};
		::gpk::sc_t bufferBattlesLost		[32]	= {};
		::gpk::sc_t bufferEscapesSucceeded	[32]	= {};
		//char bufferEscapesFailed	[32]	= {};
		::gpk::sc_t bufferEnemiesKilled	[32]	= {};
		::gpk::sc_t bufferAttacksHit		[32]	= {};
		::gpk::sc_t bufferAttacksMissed	[32]	= {};
		::gpk::sc_t bufferAttacksReceived	[32]	= {};
		::gpk::sc_t bufferAttacksAvoided	[32]	= {};
		::gpk::sc_t bufferPotionsUsed		[32]	= {};
		::gpk::sc_t bufferGrenadesUsed		[32]	= {};

		const CDeadCharacter					& deadCharacter									= namesMemorial[i];
		sprintf_s(bufferMoneyEarned			, "%lli", (::gpk::s3_t)deadCharacter.Score.MoneyEarned		);
		sprintf_s(bufferMoneySpent			, "%lli", (::gpk::s3_t)deadCharacter.Score.MoneySpent		);
		sprintf_s(bufferDamageDealt			, "%lli", (::gpk::s3_t)deadCharacter.Score.DamageDealt		);
		sprintf_s(bufferDamageTaken			, "%lli", (::gpk::s3_t)deadCharacter.Score.DamageTaken		);
		sprintf_s(bufferTurnsPlayed			, "%lli", (::gpk::s3_t)deadCharacter.Score.TurnsPlayed		);
		sprintf_s(bufferBattlesWon			, "%lli", (::gpk::s3_t)deadCharacter.Score.BattlesWon		);
		sprintf_s(bufferBattlesLost			, "%lli", (::gpk::s3_t)deadCharacter.Score.BattlesLost		);
		sprintf_s(bufferEscapesSucceeded	, "%lli", (::gpk::s3_t)deadCharacter.Score.EscapesSucceeded	);
		//sprintf_s(bufferEscapesFailed		, "%lli", (int64_t)deadCharacter.Score.EscapesFailed	);
		sprintf_s(bufferEnemiesKilled		, "%lli", (::gpk::s3_t)deadCharacter.Score.EnemiesKilled	);
		sprintf_s(bufferAttacksHit			, "%lli", (::gpk::s3_t)deadCharacter.Score.AttacksHit		);
		sprintf_s(bufferAttacksMissed		, "%lli", (::gpk::s3_t)deadCharacter.Score.AttacksMissed	);
		sprintf_s(bufferAttacksReceived		, "%lli", (::gpk::s3_t)deadCharacter.Score.AttacksReceived	);
		sprintf_s(bufferAttacksAvoided		, "%lli", (::gpk::s3_t)deadCharacter.Score.AttacksAvoided	);
		sprintf_s(bufferPotionsUsed			, "%lli", (::gpk::s3_t)deadCharacter.Score.UsedPotions		);
		sprintf_s(bufferGrenadesUsed		, "%lli", (::gpk::s3_t)deadCharacter.Score.UsedGrenades		);

		static const ::gpk::sc_t format0[]		=
			"Turns Played        : %-8.8s - "
			"Battles Won         : %-8.8s - "
			"Battles Lost        : %-8.8s - "
			"Escapes Succeeded   : %-8.8s"
			//"Escapes Failed      : %-6.6s - "
			;
		static const ::gpk::sc_t format1[]		=
			"Damage Dealt        : %-8.8s - "
			"Damage Taken        : %-8.8s - "
			"Enemies Killed      : %-8.8s - "
			;
		static const ::gpk::sc_t format2[]		=
			"Attacks Hit         : %-8.8s - "
			"Attacks Missed      : %-8.8s - "
			"Attacks Received    : %-8.8s - "
			"Attacks Avoided     : %-8.8s - "
			;
		static const ::gpk::sc_t format3[]		=
			"Potions Used        : %-8.8s - "
			"Grenades Used       : %-8.8s"
			;
		static const ::gpk::sc_t format4[]		=
			"Money Earned        : %-8.8s - "
			"Money Spent         : %-8.8s"
			;
		::gpk::s2_t					messageColor			= ::klib::ASCII_COLOR_INDEX_GREEN;
		::gpk::s2_t					offsetX					= 4;
		if((curLine+=2) >= 0 && (curLine < bbHeight))
			::klib::printfToRectColored((::gpk::sc_t*)display, width, depth, textAttributes, (::gpk::u1_t)messageColor, curLine, 0, ::klib::SCREEN_CENTER, "-- %s --", deadCharacter.Name.begin());

		messageColor = ::klib::ASCII_COLOR_INDEX_DARKGREY;
		if((curLine+=2) >= 0 && curLine < bbHeight)
			offsetX = printfToRectColored((::gpk::sc_t*)display, width, depth, textAttributes, (::gpk::u1_t)messageColor, curLine, 3, ::klib::SCREEN_LEFT, format0
				, bufferTurnsPlayed
				, bufferBattlesWon
				, bufferBattlesLost
				, bufferEscapesSucceeded
				//, bufferEscapesFailed
				);
		if((curLine+=1) >= 0 && curLine < bbHeight)
			::klib::printfToRectColored((::gpk::sc_t*)display, width, depth, textAttributes, (::gpk::u1_t)messageColor, curLine, offsetX, ::klib::SCREEN_LEFT, format1
				, bufferDamageDealt
				, bufferDamageTaken
				, bufferEnemiesKilled
				);
		if((curLine+=1) >= 0 && curLine < bbHeight)
			::klib::printfToRectColored((::gpk::sc_t*)display, width, depth, textAttributes, (::gpk::u1_t)messageColor, curLine, offsetX, ::klib::SCREEN_LEFT, format2
				, bufferAttacksHit
				, bufferAttacksMissed
				, bufferAttacksReceived
				, bufferAttacksAvoided
				);
		if((curLine+=1) >= 0 && curLine < bbHeight)
			::klib::printfToRectColored((::gpk::sc_t*)display, width, depth, textAttributes, (::gpk::u1_t)messageColor, curLine, offsetX, ::klib::SCREEN_LEFT, format3
				, bufferPotionsUsed
				, bufferGrenadesUsed
				);
		if((curLine+=1) >= 0 && curLine < bbHeight)
			::klib::printfToRectColored((::gpk::sc_t*)display, width, depth, textAttributes, (::gpk::u1_t)messageColor, curLine, offsetX, ::klib::SCREEN_LEFT, format4
				, bufferMoneyEarned
				, bufferMoneySpent
				);
	}

	maxDifference	= ::gpk::max(curLine - curDifference, maxDifference);
	offset			-= lastFrameTime * 6.0;

	if( offset <= -maxDifference )
		offset			+= depth + maxDifference;

	return returnValue;
}


void										klib::drawAndPresentGame		(SGame& instanceGame, ::klib::SASCIITarget& target)																													{
	static ::gpk::STimer							frameMeasure;
	static ::gpk::STimer							animTimer;
	static ::klib::SAccumulator<::gpk::f3_t>				animTimerAccum					= {0.0, 1.00};
	// increase time
	animTimer.Frame();
	// Check for help display
	if(animTimerAccum.Accumulate(animTimer.LastTimeSeconds))
		animTimerAccum.Value						= 0;

	::drawStateBackground(instanceGame);


	::gpk::u2_t										bbWidth							= target.Width		();
	::gpk::u2_t										bbHeight						= target.Height		();
	::gpk::u0_t											* bbChar						= target.Characters	.begin();
	::gpk::u1_t										* bbColor						= target.Colors		.begin();

	// Print log
	::showMenu(instanceGame);

	::gpk::rt<::gpk::sc_t, ::gpk::u1_t>			& displayGlobal					= instanceGame.GlobalDisplay	.Screen;
	::gpk::rt<::gpk::sc_t, ::gpk::u1_t>			& displayTactical				= instanceGame.TacticalDisplay	.Screen;
	const ::gpk::n2<::gpk::u2_t>					& displayMetricsGlobal			= displayGlobal		.metrics();
	const ::gpk::n2<::gpk::u2_t>					& displayMetricsTactical		= displayTactical	.metrics();

	const ::gpk::s2_t									MAX_LOG_LINES					= (instanceGame.State.State == GAME_STATE_WELCOME_COMMANDER || ::gpk::bit_true(instanceGame.Flags, GAME_FLAGS_TACTICAL)) ? 30 : 4;
	::gpk::s2_t											logSize							= (::gpk::s2_t)instanceGame.Messages.UserLog.size();
	for(::gpk::u2_t iLogLine=0, logLineCount = ::gpk::min(MAX_LOG_LINES, logSize); iLogLine< logLineCount; ++iLogLine)
		::klib::lineToRectColored(displayGlobal.Color.View, displayGlobal.DepthStencil.View, instanceGame.Messages.UserLog[logSize-1-iLogLine].Color, bbHeight-9-iLogLine, 1, ::klib::SCREEN_LEFT, instanceGame.Messages.UserLog[logSize-1-iLogLine].Message.begin());

	drawDisplay(displayGlobal.Color.View, 0, 0, target);
	memcpy(bbColor, displayGlobal.DepthStencil.begin(), displayGlobal.size() * sizeof(::gpk::u1_t));

	//drawDisplay(instanceGame.MenuDisplay, 0);
	switch(instanceGame.State.State) {
	//case GAME_STATE_MENU_ACTION:
	case GAME_STATE_MENU_LAN_MISSION	:
	case GAME_STATE_TACTICAL_CONTROL	:
	case GAME_STATE_START_MISSION		: drawDisplay(displayTactical.Color.View, TACTICAL_DISPLAY_POSY, (displayMetricsGlobal.x >> 1) - (displayMetricsTactical.x >> 1), target);	break;
	case GAME_STATE_CREDITS				: drawCredits((::gpk::sc_t*)bbChar, bbWidth, bbHeight, instanceGame.FrameTimer.LastTimeSeconds, namesSpecialThanks, instanceGame.State);																		break;
	case GAME_STATE_MEMORIAL			: drawMemorial((::gpk::sc_t*)bbChar, bbWidth, bbHeight, displayGlobal.DepthStencil.begin(), instanceGame.FrameTimer.LastTimeSeconds, instanceGame.Players[0].Memorial, instanceGame.State);	break;
	case GAME_STATE_WELCOME_COMMANDER	:
	case GAME_STATE_MENU_SQUAD_SETUP	:
	case GAME_STATE_MENU_EQUIPMENT		: break;
	default:
		drawDisplay(displayTactical.Color.View, TACTICAL_DISPLAY_POSY, (displayMetricsGlobal.x >> 1) - (displayMetricsTactical.x >> 1), target);
	}


	switch(instanceGame.State.State) {
	//case GAME_STATE_MENU_ACTION:
	case GAME_STATE_MENU_LAN_MISSION	:
	case GAME_STATE_TACTICAL_CONTROL	:
	case GAME_STATE_START_MISSION		:
		for(::gpk::u2_t y = 0; y < displayMetricsTactical.y; ++y)
			memcpy(&bbColor[(TACTICAL_DISPLAY_POSY + y) * bbWidth + ((bbWidth >> 1) - (displayMetricsTactical.x >> 1))], &displayTactical.DepthStencil[y][0], displayMetricsTactical.x * sizeof(::gpk::u1_t));
		break;
	case GAME_STATE_CREDITS				:
	case GAME_STATE_MEMORIAL			:
	case GAME_STATE_WELCOME_COMMANDER	:
	case GAME_STATE_MENU_SQUAD_SETUP	:
	case GAME_STATE_MENU_EQUIPMENT		: break;
	default:
		for(::gpk::u2_t y = 0; y<displayMetricsTactical.y; ++y)
			memcpy(&bbColor[(TACTICAL_DISPLAY_POSY + y) * bbWidth + ((bbWidth >> 1) - (displayMetricsTactical.x >> 1))], &displayTactical.DepthStencil[y][0], displayMetricsTactical.x * sizeof(::gpk::u1_t));
	}

	// Frame timer
	frameMeasure.Frame();
	instanceGame.FrameTimer.Frame();
	if(instanceGame.FrameTimer.LastTimeSeconds >= 0.150001)
		instanceGame.FrameTimer.LastTimeSeconds		= 0.150001;

	//int32_t											actualOffsetX;

	// Print some debugging information
	if(::gpk::bit_true(instanceGame.Flags,GAME_FLAGS_HELPON)) {
		::gpk::s2_t											offsetYHelp						= 0;
		++offsetYHelp; ::klib::lineToRectColored(target, ::klib::ASCII_COLOR_INDEX_YELLOW	, offsetYHelp, 2, ::klib::SCREEN_RIGHT, "Help!!! Press F1 to hide.");
		++offsetYHelp;
		++offsetYHelp; ::klib::lineToRectColored(target, ::klib::ASCII_COLOR_INDEX_ORANGE	, offsetYHelp, bbWidth/4*3, ::klib::SCREEN_LEFT, "Keys:");
		++offsetYHelp; ::klib::lineToRectColored(target, ::klib::ASCII_COLOR_INDEX_DARKGREY	, offsetYHelp, bbWidth/4*3, ::klib::SCREEN_LEFT, "Up    : Menu cursor up.");
		++offsetYHelp; ::klib::lineToRectColored(target, ::klib::ASCII_COLOR_INDEX_DARKGREY	, offsetYHelp, bbWidth/4*3, ::klib::SCREEN_LEFT, "Down  : Menu cursor down.");
		++offsetYHelp; ::klib::lineToRectColored(target, ::klib::ASCII_COLOR_INDEX_DARKGREY	, offsetYHelp, bbWidth/4*3, ::klib::SCREEN_LEFT, "Left  : Previous menu page.");
		++offsetYHelp; ::klib::lineToRectColored(target, ::klib::ASCII_COLOR_INDEX_DARKGREY	, offsetYHelp, bbWidth/4*3, ::klib::SCREEN_LEFT, "Right : Next menu page.");
		++offsetYHelp; ::klib::lineToRectColored(target, ::klib::ASCII_COLOR_INDEX_DARKGREY	, offsetYHelp, bbWidth/4*3, ::klib::SCREEN_LEFT, "Enter : Select menu option.");
		++offsetYHelp;
		++offsetYHelp; ::klib::lineToRectColored(target, ::klib::ASCII_COLOR_INDEX_ORANGE	, offsetYHelp, bbWidth/4*3, ::klib::SCREEN_LEFT, "Mouse:");
		++offsetYHelp; ::klib::lineToRectColored(target, ::klib::ASCII_COLOR_INDEX_DARKGREY	, offsetYHelp, bbWidth/4*3, ::klib::SCREEN_LEFT, "Left Click  : Select menu option");
		++offsetYHelp; ::klib::lineToRectColored(target, ::klib::ASCII_COLOR_INDEX_DARKGREY	, offsetYHelp, bbWidth/4*3, ::klib::SCREEN_LEFT, "Left Click  : Select move destination");
		++offsetYHelp; ::klib::lineToRectColored(target, ::klib::ASCII_COLOR_INDEX_DARKGREY	, offsetYHelp, bbWidth/4*3, ::klib::SCREEN_LEFT, "Left Click  : Select attack target");
		++offsetYHelp; ::klib::lineToRectColored(target, ::klib::ASCII_COLOR_INDEX_DARKGREY	, offsetYHelp, bbWidth/4*3, ::klib::SCREEN_LEFT, "Right Click : Return to the previous screen.");
		++offsetYHelp;
		++offsetYHelp; ::klib::lineToRectColored(target, (animTimerAccum.Value > 0.5) ? ::klib::ASCII_COLOR_INDEX_CYAN		:	::klib::ASCII_COLOR_INDEX_DARKBLUE		, offsetYHelp, bbWidth/4*3, ::klib::SCREEN_LEFT, "\x0C, \x0B: Blue characters are your own squad.");
		++offsetYHelp; ::klib::lineToRectColored(target, (animTimerAccum.Value > 0.5) ? ::klib::ASCII_COLOR_INDEX_MAGENTA	:	::klib::ASCII_COLOR_INDEX_DARKMAGENTA	, offsetYHelp, bbWidth/4*3, ::klib::SCREEN_LEFT, "\x0C, \x0B: Magenta characters are your ally squads.");
		++offsetYHelp; ::klib::lineToRectColored(target, (animTimerAccum.Value > 0.5) ? ::klib::ASCII_COLOR_INDEX_RED		:	::klib::ASCII_COLOR_INDEX_DARKRED		, offsetYHelp, bbWidth/4*3, ::klib::SCREEN_LEFT, "\x0C, \x0B: Red characters are your enemies.");
		++offsetYHelp; ::klib::lineToRectColored(target, (animTimerAccum.Value > 0.5) ? ::klib::ASCII_COLOR_INDEX_ORANGE	:	::klib::ASCII_COLOR_INDEX_DARKYELLOW	, offsetYHelp, bbWidth/4*3, ::klib::SCREEN_LEFT, "\x04: Money is picked up when you walk over it.");
		++offsetYHelp; ::klib::lineToRectColored(target, (animTimerAccum.Value > 0.5) ? ::klib::ASCII_COLOR_INDEX_WHITE		:	::klib::ASCII_COLOR_INDEX_DARKGREY		, offsetYHelp, bbWidth/4*3, ::klib::SCREEN_LEFT, "\xB9: Obstacles turn gray when destroyed.");
		++offsetYHelp;
		++offsetYHelp; ::klib::lineToRectColored(target, ::klib::ASCII_COLOR_INDEX_YELLOW		, offsetYHelp, bbWidth/4*3, ::klib::SCREEN_LEFT, "Melee attacks and grenades currently require ");
		++offsetYHelp; ::klib::lineToRectColored(target, ::klib::ASCII_COLOR_INDEX_YELLOW		, offsetYHelp, bbWidth/4*3, ::klib::SCREEN_LEFT, "a valid target selected in order to work!");
	}
	else
		::klib::lineToRectColored(target, ::klib::ASCII_COLOR_INDEX_YELLOW, 1, 2, ::klib::SCREEN_RIGHT, "Press F1 to display help.");

	::klib::printfToRectColored(target, ::klib::ASCII_COLOR_INDEX_DARKGREEN	, bbHeight-4, 1, ::klib::SCREEN_LEFT, "Mouse: %i, %i."				, instanceGame.FrameInput.Mouse.Deltas.x, instanceGame.FrameInput.Mouse.Deltas.y);
	::klib::printfToRectColored(target, ::klib::ASCII_COLOR_INDEX_GREEN		, bbHeight-3, 1, ::klib::SCREEN_LEFT, "Frame time: %.5f seconds."	, instanceGame.FrameTimer.LastTimeSeconds	);
	::klib::printfToRectColored(target, ::klib::ASCII_COLOR_INDEX_CYAN		, bbHeight-2, 1, ::klib::SCREEN_LEFT, "Frames last second: %f."		, instanceGame.FrameTimer.FramesLastSecond	);
	time_t											curTimeWithUnreliableSize		= 0;
	{
		::std::lock_guard								thelock							(instanceGame.ServerTimeMutex);
		curTimeWithUnreliableSize					= instanceGame.ServerTime;
	}
	::gpk::sc_t											send_buffer[64]					= {};
	ctime_s(send_buffer, sizeof(send_buffer), &curTimeWithUnreliableSize);

	::gpk::apod<::gpk::sc_t>						serverTime						= ::gpk::vcs{"Server time: "};
	serverTime.append_string({send_buffer, (::gpk::u2_t)strlen(send_buffer) - 1});
	serverTime									= ::gpk::vcc{serverTime.begin(), serverTime.size() - 2};
	::klib::printfToRectColored(target, ::klib::ASCII_COLOR_INDEX_CYAN		, bbHeight-2, 0, ::klib::SCREEN_CENTER, "%s.", serverTime.begin());
	::klib::printfToRectColored(target, ::klib::ASCII_COLOR_INDEX_DARKGREY	, bbHeight-1, 0, ::klib::SCREEN_CENTER, "%s.", instanceGame.Messages.StateMessage.begin());

	// Print user error messages and draw cursor.
	if(instanceGame.State.State != GAME_STATE_CREDITS) {
		::klib::SGamePlayer									& player						= instanceGame.Players[PLAYER_INDEX_USER];
		::gpk::s3_t											finalMissionCost				= ::klib::missionCost(player, player.Tactical.Squad, player.Tactical.Squad.Size);
		::gpk::s3_t											playerFunds						= instanceGame.Players[PLAYER_INDEX_USER].Tactical.Money;
		::klib::printfToRectColored(target, (finalMissionCost > playerFunds) ? ::klib::ASCII_COLOR_INDEX_ORANGE : ::klib::ASCII_COLOR_INDEX_CYAN	, bbHeight-17, 1, ::klib::SCREEN_RIGHT, "Squad size: %i."	, instanceGame.Players[PLAYER_INDEX_USER].Tactical.Squad.Size);
		::klib::printfToRectColored(target, ::klib::ASCII_COLOR_INDEX_YELLOW	, bbHeight-5, 0, ::klib::SCREEN_CENTER, "%s", instanceGame.Messages.UserMessage	.begin());
		::klib::printfToRectColored(target, ::klib::ASCII_COLOR_INDEX_CYAN		, bbHeight-4, 0, ::klib::SCREEN_CENTER, "%s", instanceGame.Messages.UserSuccess	.begin());
		::klib::printfToRectColored(target, ::klib::ASCII_COLOR_INDEX_RED		, bbHeight-3, 0, ::klib::SCREEN_CENTER, "%s", instanceGame.Messages.UserMiss	.begin());
		::klib::printfToRectColored(target, ::klib::ASCII_COLOR_INDEX_RED		, bbHeight-2, 0, ::klib::SCREEN_CENTER, "%s", instanceGame.Messages.UserError	.begin());

		// Draw cursor
		::gpk::s2_t mouseX = instanceGame.FrameInput.Mouse.Deltas.x, mouseY = instanceGame.FrameInput.Mouse.Deltas.y;
		bbColor[mouseY*bbWidth+mouseX] =
			( ((bbColor[mouseY*bbWidth+mouseX] & 0xF0) >> 4)
			| ((bbColor[mouseY*bbWidth+mouseX] & 0x0F) << 4)
			);
	}

	// increase coins
	static ::klib::STimer							profitTimer;
	static ::klib::SAccumulator<::gpk::f3_t>				profitTimerAccum				= {0.0, 3.0};

	profitTimer.Frame();
	if( profitTimerAccum.Accumulate(profitTimer.LastTimeSeconds) ) {
		instanceGame.Players[PLAYER_INDEX_USER].Tactical.Money++;
		profitTimerAccum.Value						= 0;
	}

	static ::klib::STimer							keyTimer;
	static ::klib::SAccumulator<::gpk::f3_t>				keyTimerAccum					= {0.0, .50};
	// increase time
	keyTimer.Frame();
	// Check for help display
	if(keyTimerAccum.Accumulate(keyTimer.LastTimeSeconds) && instanceGame.FrameInput.Keys[VK_F1]) {
		if(::gpk::bit_true(instanceGame.Flags, GAME_FLAGS_HELPON))
			instanceGame.Flags = ::gpk::bit_clear(instanceGame.Flags, GAME_FLAGS_HELPON);
		else
			instanceGame.Flags = ::gpk::bit_set(instanceGame.Flags, GAME_FLAGS_HELPON);
		keyTimerAccum.Value								= 0;
	}
}

static void									drawIntro						( SGame& instanceGame ) {
	drawFireBackground(instanceGame.TacticalDisplay, instanceGame.FrameTimer.LastTimeSeconds);
	::gpk::s2_t											displayDepth					= (::gpk::s2_t)instanceGame.TacticalDisplay.Screen.metrics().y;

	static const	::gpk::vcs		words			[]				= {"Vulgar", "Display", "of", "Power"};
	for( ::gpk::u2_t i=0; i < ::gpk::size(words); ++i) {
		::gpk::u2_t										offsetY							= (::gpk::u2_t)((displayDepth >> 1)-(::gpk::size(words) >> 1) + i * 2);
		//uint32_t										offsetX							=
			printfToGridColored(instanceGame.TacticalDisplay.Screen.Color.View, instanceGame.TacticalDisplay.Screen.DepthStencil, ::klib::ASCII_COLOR_INDEX_ORANGE, offsetY, 0, ::klib::SCREEN_CENTER, "%s", words[i].begin());
	}
}


::gpk::sc_t										klib::getASCIIWall				(const ::gpk::view_array<const ::klib::SEntityRecord<::klib::SStageProp>> definitions, const ::gpk::grid<const STileProp>& propGrid, ::gpk::s2_t x, ::gpk::s2_t z) {
	::klib::SASCIIWallConnection					connection						= {false};

	::gpk::sc_t											result							= '-';
	static	const ::gpk::vcs			labelWall						= "Wall";

	::gpk::b8_t											bIsReinforced					= propGrid[z][x].Modifier > 0;

	if(x - 1 >= 0								&& propGrid[z    ][x - 1].Definition != -1 && definitions[propGrid[z    ][x - 1].Definition].Name == labelWall) { connection.Left	= true;	if(propGrid[z    ][x - 1].Modifier > 0) connection.ReinforcedLeft	= true; }
	if(x + 1 < (::gpk::s2_t)propGrid.metrics().x	&& propGrid[z    ][x + 1].Definition != -1 && definitions[propGrid[z    ][x + 1].Definition].Name == labelWall) { connection.Right	= true;	if(propGrid[z    ][x + 1].Modifier > 0) connection.ReinforcedRight	= true; }
	if(z - 1 >= 0								&& propGrid[z - 1][x    ].Definition != -1 && definitions[propGrid[z - 1][x    ].Definition].Name == labelWall) { connection.Top	= true;	if(propGrid[z - 1][x    ].Modifier > 0) connection.ReinforcedTop	= true; }
	if(z + 1 < (::gpk::s2_t)propGrid.metrics().y	&& propGrid[z + 1][x    ].Definition != -1 && definitions[propGrid[z + 1][x    ].Definition].Name == labelWall) { connection.Bottom	= true;	if(propGrid[z + 1][x    ].Modifier > 0) connection.ReinforcedBottom	= true; }

		 if(connection.Bottom	&& connection.Top		&& connection.Left && connection.Right	) { result = ::klib::resolveASCIIConnectionCross			(bIsReinforced, connection); }
	else if(connection.Left		&& connection.Right		&& connection.Top						) { result = ::klib::resolveASCIIConnectionHorizontalUp		(bIsReinforced, connection); }
	else if(connection.Left		&& connection.Right		&& connection.Bottom					) { result = ::klib::resolveASCIIConnectionHorizontalDown	(bIsReinforced, connection); }
	else if(connection.Top		&& connection.Bottom	&& connection.Right						) { result = ::klib::resolveASCIIConnectionVerticalRight	(bIsReinforced, connection); }
	else if(connection.Top		&& connection.Bottom	&& connection.Left						) { result = ::klib::resolveASCIIConnectionVerticalLeft		(bIsReinforced, connection); }
	else if(connection.Top		&& connection.Right												) { result = ::klib::resolveASCIICornerUpRight				(bIsReinforced, connection); }
	else if(connection.Top		&& connection.Left												) { result = ::klib::resolveASCIICornerUpLeft				(bIsReinforced, connection); }
	else if(connection.Bottom	&& connection.Right												) { result = ::klib::resolveASCIICornerDownRight			(bIsReinforced, connection); }
	else if(connection.Bottom	&& connection.Left												) { result = ::klib::resolveASCIICornerDownLeft				(bIsReinforced, connection); }
	//else iconnection.(bTop	&& connection.Bottom											) { result = ::klib::resolveASCIIVertical					(bIsReinforced, connection); }
	//else iconnection.(bLeft	&& connection.Right												) { result = ::klib::resolveASCIIHorizontal					(bIsReinforced, connection); }
	else if(connection.Top		|| connection.Bottom											) { result = ::klib::resolveASCIIVertical					(bIsReinforced, connection); }
	else if(connection.Left		|| connection.Right												) { result = ::klib::resolveASCIIHorizontal					(bIsReinforced, connection); }

	return result;
}

::gpk::u1_t									klib::getPlayerColor			( const ::klib::STacticalInfo & tacticalInfo, const ::klib::STacticalPlayer & boardPlayer, ::gpk::s0_t indexBoardPlayer, ::gpk::s0_t indexPlayerViewer, ::gpk::b8_t bIsSelected )	{
	::gpk::u1_t										color							= ::klib::ASCII_COLOR_INDEX_BLACK;
	if(tacticalInfo.Setup.TeamPerPlayer[indexBoardPlayer] == tacticalInfo.Setup.TeamPerPlayer[indexPlayerViewer]) {
		if(indexBoardPlayer == indexPlayerViewer)
			color								= (bIsSelected) ? ::klib::ASCII_COLOR_INDEX_CYAN : ::klib::ASCII_COLOR_INDEX_DARKBLUE;
		else
			color								= (bIsSelected) ? ::klib::ASCII_COLOR_INDEX_MAGENTA : ::klib::ASCII_COLOR_INDEX_DARKMAGENTA;
	}
	else {
		switch(boardPlayer.Control.Type) {
		case PLAYER_CONTROL_REMOTE	:
		case PLAYER_CONTROL_LOCAL	: color		= (bIsSelected) ? ::klib::ASCII_COLOR_INDEX_RED : ::klib::ASCII_COLOR_INDEX_DARKRED;
			break;

		case PLAYER_CONTROL_AI:
			switch(boardPlayer.Control.AIMode) {
			case PLAYER_AI_NEUTRAL		: color		= bIsSelected ? ::klib::ASCII_COLOR_INDEX_DARKGREY	: ::klib::ASCII_COLOR_INDEX_DARKGREY	; break;
			case PLAYER_AI_FEARFUL		: color		= bIsSelected ? ::klib::ASCII_COLOR_INDEX_DARKGREY	: ::klib::ASCII_COLOR_INDEX_DARKGREY	; break;
			case PLAYER_AI_CURIOUS		: color		= bIsSelected ? ::klib::ASCII_COLOR_INDEX_DARKGREY	: ::klib::ASCII_COLOR_INDEX_DARKGREY	; break;
			case PLAYER_AI_ASSISTS		: color		= bIsSelected ? ::klib::ASCII_COLOR_INDEX_WHITE		: ::klib::ASCII_COLOR_INDEX_GREEN		; break;
			case PLAYER_AI_RIOTERS		: color		= bIsSelected ? ::klib::ASCII_COLOR_INDEX_YELLOW	: ::klib::ASCII_COLOR_INDEX_ORANGE		; break;
			case PLAYER_AI_VIOLENT		: color		= bIsSelected ? ::klib::ASCII_COLOR_INDEX_YELLOW	: ::klib::ASCII_COLOR_INDEX_ORANGE		; break;
			case PLAYER_AI_TEAMERS		: color		= bIsSelected ? ::klib::ASCII_COLOR_INDEX_RED		: ::klib::ASCII_COLOR_INDEX_DARKRED		; break;
			}
		}
	}
	return color;
}

::gpk::u1_t									klib::getStatusColor		( COMBAT_STATUS status, ::gpk::b8_t bSwap, ::gpk::u1_t defaultColor )																																	{
	static ::klib::SStatusColor						statusColors	[32];
	static const ::gpk::s2_t							initedColors				= ::klib::initStatusColors(statusColors);

	::gpk::u2_t										bitIndex					= (::gpk::u2_t)-1;

		 if(::gpk::bit_true(status, COMBAT_STATUS_FROZEN	)) { bitIndex	= getBitIndex(COMBAT_STATUS_FROZEN		, MAX_COMBAT_STATUS_COUNT); }
	else if(::gpk::bit_true(status, COMBAT_STATUS_PANIC		)) { bitIndex	= getBitIndex(COMBAT_STATUS_PANIC		, MAX_COMBAT_STATUS_COUNT); }
	else if(::gpk::bit_true(status, COMBAT_STATUS_SLEEP		)) { bitIndex	= getBitIndex(COMBAT_STATUS_SLEEP		, MAX_COMBAT_STATUS_COUNT); }
	else if(::gpk::bit_true(status, COMBAT_STATUS_STUN		)) { bitIndex	= getBitIndex(COMBAT_STATUS_STUN		, MAX_COMBAT_STATUS_COUNT); }
	else if(::gpk::bit_true(status, COMBAT_STATUS_SHOCK		)) { bitIndex	= getBitIndex(COMBAT_STATUS_SHOCK		, MAX_COMBAT_STATUS_COUNT); }
	else if(::gpk::bit_true(status, COMBAT_STATUS_PETRIFY	)) { bitIndex	= getBitIndex(COMBAT_STATUS_PETRIFY		, MAX_COMBAT_STATUS_COUNT); }
	else if(::gpk::bit_true(status, COMBAT_STATUS_CHARMED	)) { bitIndex	= getBitIndex(COMBAT_STATUS_CHARMED		, MAX_COMBAT_STATUS_COUNT); }
	else if(::gpk::bit_true(status, COMBAT_STATUS_BERSERK	)) { bitIndex	= getBitIndex(COMBAT_STATUS_BERSERK		, MAX_COMBAT_STATUS_COUNT); }
	else if(::gpk::bit_true(status, COMBAT_STATUS_BLEEDING	)) { bitIndex	= getBitIndex(COMBAT_STATUS_BLEEDING	, MAX_COMBAT_STATUS_COUNT); }
	else if(::gpk::bit_true(status, COMBAT_STATUS_POISON	)) { bitIndex	= getBitIndex(COMBAT_STATUS_POISON		, MAX_COMBAT_STATUS_COUNT); }
	else if(::gpk::bit_true(status, COMBAT_STATUS_BURN		)) { bitIndex	= getBitIndex(COMBAT_STATUS_BURN		, MAX_COMBAT_STATUS_COUNT); }
	else if(::gpk::bit_true(status, COMBAT_STATUS_FREEZING	)) { bitIndex	= getBitIndex(COMBAT_STATUS_FREEZING	, MAX_COMBAT_STATUS_COUNT); }
	else if(::gpk::bit_true(status, COMBAT_STATUS_WEAKNESS	)) { bitIndex	= getBitIndex(COMBAT_STATUS_WEAKNESS	, MAX_COMBAT_STATUS_COUNT); }
	else if(::gpk::bit_true(status, COMBAT_STATUS_SLOW		)) { bitIndex	= getBitIndex(COMBAT_STATUS_SLOW		, MAX_COMBAT_STATUS_COUNT); }
	else if(::gpk::bit_true(status, COMBAT_STATUS_BULLIED	)) { bitIndex	= getBitIndex(COMBAT_STATUS_BULLIED		, MAX_COMBAT_STATUS_COUNT); }
	else if(::gpk::bit_true(status, COMBAT_STATUS_DRUNK		)) { bitIndex	= getBitIndex(COMBAT_STATUS_DRUNK		, MAX_COMBAT_STATUS_COUNT); }
	else if(::gpk::bit_true(status, COMBAT_STATUS_BLIND		)) { bitIndex	= getBitIndex(COMBAT_STATUS_BLIND		, MAX_COMBAT_STATUS_COUNT); }
	else if(::gpk::bit_true(status, COMBAT_STATUS_RAGE		)) { bitIndex	= getBitIndex(COMBAT_STATUS_RAGE		, MAX_COMBAT_STATUS_COUNT); }
	else if(::gpk::bit_true(status, COMBAT_STATUS_INVISIBLE	)) { bitIndex	= getBitIndex(COMBAT_STATUS_INVISIBLE	, MAX_COMBAT_STATUS_COUNT); }
	else if(::gpk::bit_true(status, COMBAT_STATUS_BLACKOUT	)) { bitIndex	= getBitIndex(COMBAT_STATUS_BLACKOUT	, MAX_COMBAT_STATUS_COUNT); }
	if(bitIndex != -1)
		defaultColor														= (bSwap ?	statusColors[bitIndex].Bright : statusColors[bitIndex].Dark);

	return defaultColor;
}

static ::gpk::s2_t							displayEntityStatus				(::gpk::gchar display, ::gpk::gu16 textAttributes, ::gpk::s2_t offsetY, ::gpk::s2_t offsetX, const SEntityStatus& entityStatus)										{
	::gpk::s2_t										iLine							= 0;
	if(entityStatus.Inflict		)	iLine += displayFlag(display, textAttributes, {offsetX, offsetY+iLine}, entityStatus.Inflict	, MAX_COMBAT_STATUS_COUNT, ::klib::ASCII_COLOR_INDEX_YELLOW, ::klib::ASCII_COLOR_INDEX_RED	, ::gpk::vcs{"- Inflicts: %-14.14s"});
	if(entityStatus.Immunity	)	iLine += displayFlag(display, textAttributes, {offsetX, offsetY+iLine}, entityStatus.Immunity	, MAX_COMBAT_STATUS_COUNT, ::klib::ASCII_COLOR_INDEX_YELLOW, ::klib::ASCII_COLOR_INDEX_CYAN	, ::gpk::vcs{"- Immunity: %-14.14s"});

	return iLine;
}

static ::gpk::s2_t							displayEntityEffect				(::gpk::gchar display, ::gpk::gu16 textAttributes, ::gpk::s2_t offsetY, ::gpk::s2_t offsetX, const SEntityEffect& entityEffect)										{
	::gpk::s2_t										iLine							= 0;
	if(entityEffect.Attack	)	iLine += displayFlag(display, textAttributes, {offsetX, offsetY+iLine}, entityEffect.Attack		, MAX_ATTACK_EFFECT_COUNT	, ::klib::ASCII_COLOR_INDEX_YELLOW, ::klib::ASCII_COLOR_INDEX_RED	, ::gpk::vcs{"- Attack effect: %-14.14s"	});
	if(entityEffect.Defend	)	iLine += displayFlag(display, textAttributes, {offsetX, offsetY+iLine}, entityEffect.Defend		, MAX_DEFEND_EFFECT_COUNT	, ::klib::ASCII_COLOR_INDEX_YELLOW, ::klib::ASCII_COLOR_INDEX_CYAN	, ::gpk::vcs{"- Defend effect: %-14.14s"	});
	if(entityEffect.Passive	)	iLine += displayFlag(display, textAttributes, {offsetX, offsetY+iLine}, entityEffect.Passive	, MAX_PASSIVE_EFFECT_COUNT	, ::klib::ASCII_COLOR_INDEX_YELLOW, ::klib::ASCII_COLOR_INDEX_GREEN	, ::gpk::vcs{"- Passive effect: %-14.14s"	});

	return iLine;
}

static ::gpk::s2_t							displayEntityTechnology			(::gpk::gchar display, ::gpk::gu16 textAttributes, ::gpk::s2_t offsetY, ::gpk::s2_t offsetX, const SEntityGrade& entityTech)											{
	::gpk::s2_t										iLine							= 0;
	if(entityTech.Tech				) iLine	+= displayFlag(display, textAttributes, {offsetX, offsetY+iLine}, entityTech.Tech				, MAX_ENTITY_TECHNOLOGY_COUNT	, ::klib::ASCII_COLOR_INDEX_YELLOW, ::klib::ASCII_COLOR_INDEX_GREEN	, ::gpk::vcs{"- Technology: %-14.14s"			});
	if(entityTech.Grade				) iLine	+= displayFlag(display, textAttributes, {offsetX, offsetY+iLine}, entityTech.Grade				, 3								, ::klib::ASCII_COLOR_INDEX_YELLOW, ::klib::ASCII_COLOR_INDEX_GREEN	, ::gpk::vcs{"- Grade: %-14.14s"				});
	if(entityTech.AttackType		) iLine	+= displayFlag(display, textAttributes, {offsetX, offsetY+iLine}, entityTech.AttackType			, MAX_ATTACK_TYPE_COUNT			, ::klib::ASCII_COLOR_INDEX_YELLOW, ::klib::ASCII_COLOR_INDEX_RED	, ::gpk::vcs{"- Attack type: %-14.14s"		});
	if(entityTech.ProjectileClass	) iLine	+= displayFlag(display, textAttributes, {offsetX, offsetY+iLine}, entityTech.ProjectileClass	, MAX_PROJECTILE_CLASS_COUNT	, ::klib::ASCII_COLOR_INDEX_YELLOW, ::klib::ASCII_COLOR_INDEX_RED	, ::gpk::vcs{"- Projectile Class: %-14.14s"	});
	if(entityTech.AmmoEffect		) iLine	+= displayFlag(display, textAttributes, {offsetX, offsetY+iLine}, entityTech.AmmoEffect			, MAX_AMMO_EFFECT_COUNT			, ::klib::ASCII_COLOR_INDEX_YELLOW, ::klib::ASCII_COLOR_INDEX_RED	, ::gpk::vcs{"- Ammo Effect: %-14.14s"		});

	return iLine;
}

void									klib::displayStatusEffectsAndTechs	(::gpk::gchar display, ::gpk::gu16 textAttributes, ::gpk::s2_t offsetY, ::gpk::s2_t offsetX, CCharacter& character)													{
	::gpk::s2_t										iLine							= 0;
	if(character.Flags.Tech.Gender)
		iLine									+= displayFlag(display, textAttributes, {offsetX, offsetY+iLine}, character.Flags.Tech.Gender, 2	, ::klib::ASCII_COLOR_INDEX_YELLOW, ::klib::ASCII_COLOR_INDEX_GREEN	, ::gpk::vcs{"- Gender: %-13.13s"});
	iLine									+= displayEntityTechnology	(display, textAttributes, offsetY+iLine, offsetX, character.FinalFlags.Tech		);
	iLine									+= displayEntityStatus		(display, textAttributes, offsetY+iLine, offsetX, character.FinalFlags.Status	);
	iLine									+= displayEntityEffect		(display, textAttributes, offsetY+iLine, offsetX, character.FinalFlags.Effect	);

	iLine += displayFlag(display, textAttributes, {offsetX, offsetY+iLine}, character.ActiveBonus.Status.Status, MAX_COMBAT_STATUS_COUNT, ::klib::ASCII_COLOR_INDEX_YELLOW, ::klib::ASCII_COLOR_INDEX_RED, ::gpk::vcs{"- Inflicted: %-14.14s"});
}

static void								displayEmptySlot				(::gpk::gchar display, ::gpk::gu16 textAttributes, ::gpk::s2_t offsetY, ::gpk::s2_t offsetX, ::gpk::s2_t agentIndex)																			{
	static const ::gpk::uP_t							LINE_SIZE						= 30;
	::gpk::u1_t									color							= ::klib::ASCII_COLOR_INDEX_GREEN;
	printfToGridColored(display, textAttributes, color, offsetY, offsetX, ::klib::SCREEN_LEFT, "-- Agent #%i: %-14.14s --", agentIndex, "Open position");
	valueToGrid(textAttributes, offsetY, offsetX+13, ::klib::SCREEN_LEFT, &(color = ::klib::ASCII_COLOR_INDEX_DARKCYAN), 1, LINE_SIZE-14);
}

static void								displayResumedAgentSlot			(const ::klib::SEntityTables & tables, ::gpk::gchar display, ::gpk::gu16 textAttributes, ::gpk::s2_t offsetY, ::gpk::s2_t offsetX, ::gpk::s2_t agentIndex, CCharacter& character)													{
	static const ::gpk::sc_t							formatAgentTitle	[]			= "-- Agent #%i:" " %-34.34s --"	;
	static const ::gpk::sc_t							formatAgentCoins	[]			= "%-21.21s: %-11.11s"				;
	static const ::gpk::sc_t							formatAgentPoints	[]			= "%-21.21s: %-10.10s"				;
	static const ::gpk::sc_t							formatAgentEquip	[]			= "%-10.10s: %-36.36s Lv. %i"		;

	static const ::gpk::uP_t							LINE_SIZE						= 56;
	::gpk::u1_t									color							= ::klib::ASCII_COLOR_INDEX_GREEN;
	::klib::printfToGridColored(display, textAttributes, color, offsetY, offsetX, ::klib::SCREEN_LEFT,  formatAgentTitle, agentIndex, character.Name.begin());
	::klib::valueToGrid(textAttributes, offsetY, offsetX+13, ::klib::SCREEN_LEFT, &color, 1, LINE_SIZE-14);
	offsetY									+= 2;

	::gpk::apod<::gpk::sc_t>					equipName;
	equipName	 = getEntityName	(tables.Profession	, character.CurrentEquip.Profession	); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentEquip, "Class"		, equipName.begin(), character.CurrentEquip.Profession	.Level);
	equipName	 = getEntityName	(tables.Weapon		, character.CurrentEquip.Weapon		); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentEquip, "Weapon"	, equipName.begin(), character.CurrentEquip.Weapon		.Level);
	equipName	 = getEntityName	(tables.Armor		, character.CurrentEquip.Armor		); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentEquip, "Armor"		, equipName.begin(), character.CurrentEquip.Armor		.Level);
	equipName	 = getEntityName	(tables.Accessory	, character.CurrentEquip.Accessory	); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentEquip, "Accessory"	, equipName.begin(), character.CurrentEquip.Accessory	.Level);

	::klib::lineToGridColored(display, textAttributes, ::klib::ASCII_COLOR_INDEX_RED, ++offsetY, offsetX, ::klib::SCREEN_LEFT, "- Final Points:");
	offsetY									+=2;

	const SEntityPoints							& agentFinalPoints				= character.FinalPoints;
	::gpk::sc_t										formattedGauge[32];

	sprintf_s(formattedGauge, "%i/%i"	, ::gpk::max(0, character.Points.LifeCurrent.Health	), agentFinalPoints.LifeMax.Health	); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Health"	, formattedGauge);
	sprintf_s(formattedGauge, "%i/%i"	, ::gpk::max(0, character.Points.LifeCurrent.Shield	), agentFinalPoints.LifeMax.Shield	); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Shield"	, formattedGauge);
	sprintf_s(formattedGauge, "%i/%i"	, ::gpk::max(0, character.Points.LifeCurrent.Mana	), agentFinalPoints.LifeMax.Mana	); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Mana"		, formattedGauge);

	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Attack.Hit						); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Hit Chance"			, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Attack.Damage					); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Damage"				, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Attack.DirectDamage.Health		); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Direct Damage Health"	, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Attack.DirectDamage.Shield		); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Direct Damage Shield"	, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Attack.DirectDamage.Mana			); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Direct Damage Mana"	, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Attack.Absorption				); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Absorption"			, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Attack.Range						); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Range"				, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Fitness.Attack					); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Attack Speed"			, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Fitness.Movement					); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Movement Speed"		, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Fitness.Reflexes					); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Reflexes"				, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Fitness.Sight					); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Sight"				, formattedGauge);

	const SEntityPoints							& agentBasePoints				= character.Points;
	sprintf_s(formattedGauge, "%lli", agentBasePoints.Coins				); printfToGrid(display, ++offsetY, offsetX, ::klib::SCREEN_LEFT, formatAgentCoins, "- Coins in wallet"		, formattedGauge);
	valueToGrid(textAttributes, offsetY, offsetX+23, ::klib::SCREEN_LEFT, &(color = ::klib::ASCII_COLOR_INDEX_ORANGE), 1, 11);
	sprintf_s(formattedGauge, "%lli", agentFinalPoints.Coins			); printfToGrid(display, ++offsetY, offsetX, ::klib::SCREEN_LEFT, formatAgentCoins, "- Coins per turn"		, formattedGauge);
	valueToGrid(textAttributes, offsetY, offsetX+23, ::klib::SCREEN_LEFT, &(color = (agentFinalPoints.Coins >= 0) ? ::klib::ASCII_COLOR_INDEX_ORANGE : ::klib::ASCII_COLOR_INDEX_RED), 1, 11);
	sprintf_s(formattedGauge, "%lli", agentBasePoints.CostMaintenance	); printfToGrid(display, ++offsetY, offsetX, ::klib::SCREEN_LEFT, formatAgentCoins, "- Salary"				, formattedGauge);
	valueToGrid(textAttributes, offsetY, offsetX+23, ::klib::SCREEN_LEFT, &(color = ::klib::ASCII_COLOR_INDEX_ORANGE), 1, 11);
	sprintf_s(formattedGauge, "%lli", agentFinalPoints.CostMaintenance	); printfToGrid(display, ++offsetY, offsetX, ::klib::SCREEN_LEFT, formatAgentCoins, "- Total Cost"			, formattedGauge);
	valueToGrid(textAttributes, offsetY, offsetX+23, ::klib::SCREEN_LEFT, &(color = ::klib::ASCII_COLOR_INDEX_ORANGE), 1, 11);
}

void									klib::displayDetailedAgentSlot		(const ::klib::SEntityTables & tables, ::gpk::gchar display, ::gpk::gu16 textAttributes, ::gpk::s2_t offsetY, ::gpk::s2_t offsetX, const CCharacter& character, ::gpk::u1_t color)										{
	static const ::gpk::sc_t							formatAgentTitle	[]			= " - %-34.34s"			;
	static const ::gpk::sc_t							formatAgentEquip	[]			= "%-36.36s Lv. %i"		;
	static const ::gpk::sc_t							formatAgentPoints	[]			= "%-21.21s: %-10.10s"	;
	static const ::gpk::sc_t							formatAgentCoins	[]			= "%-21.21s: %-11.11s"	;

	printfToGridColored(display, textAttributes, color, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentTitle, character.Name.begin());
	offsetY									+=1;

	::gpk::apod<::gpk::sc_t>					equipName;
	equipName	= ::klib::getEntityName(tables.Profession	, character.CurrentEquip.Profession	); ::klib::printfToGrid(display, offsetY++	, offsetX, ::klib::SCREEN_LEFT, formatAgentEquip, equipName.begin(), character.CurrentEquip.Profession	.Level);
	equipName	= ::klib::getEntityName(tables.Weapon		, character.CurrentEquip.Weapon		); ::klib::printfToGrid(display, offsetY++	, offsetX, ::klib::SCREEN_LEFT, formatAgentEquip, equipName.begin(), character.CurrentEquip.Weapon		.Level);
	equipName	= ::klib::getEntityName(tables.Armor		, character.CurrentEquip.Armor		); ::klib::printfToGrid(display, offsetY++	, offsetX, ::klib::SCREEN_LEFT, formatAgentEquip, equipName.begin(), character.CurrentEquip.Armor		.Level);
	equipName	= ::klib::getEntityName(tables.Accessory	, character.CurrentEquip.Accessory	); ::klib::printfToGrid(display, offsetY++	, offsetX, ::klib::SCREEN_LEFT, formatAgentEquip, equipName.begin(), character.CurrentEquip.Accessory	.Level);

	::klib::lineToGridColored(display, textAttributes, ::klib::ASCII_COLOR_INDEX_RED, ++offsetY, offsetX, ::klib::SCREEN_LEFT, "- Final Points:");
	offsetY									+=2;

	const SEntityPoints							& agentFinalPoints				= character.FinalPoints;
	::gpk::sc_t										formattedGauge[32];
	sprintf_s(formattedGauge, "%i/%i"	, ::gpk::max(0, character.Points.LifeCurrent.Health	), agentFinalPoints.LifeMax.Health	); printfToGrid(display, offsetY++	, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Health"	, formattedGauge);
	sprintf_s(formattedGauge, "%i/%i"	, ::gpk::max(0, character.Points.LifeCurrent.Shield	), agentFinalPoints.LifeMax.Shield	); printfToGrid(display, offsetY++	, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Shield"	, formattedGauge);
	sprintf_s(formattedGauge, "%i/%i"	, ::gpk::max(0, character.Points.LifeCurrent.Mana	), agentFinalPoints.LifeMax.Mana	); printfToGrid(display, offsetY++	, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Mana"	, formattedGauge);
	++offsetY;	//

	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.LifeCurrent.Health			); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Health per turn"		, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.LifeCurrent.Shield			); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Shield per turn"		, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.LifeCurrent.Mana				); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Mana per turn"		, formattedGauge);
	++offsetY;	//

	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Attack.Hit					); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Hit Chance"			, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Attack.Damage				); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Damage"				, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Attack.DirectDamage.Health	); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Direct Damage Health"	, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Attack.DirectDamage.Shield	); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Direct Damage Shield"	, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Attack.DirectDamage.Mana		); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Direct Damage Mana"	, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Attack.Absorption			); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Absorption"			, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Attack.Range					); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Range"				, formattedGauge);
	++offsetY;	//

	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Fitness.Attack				); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Attack Speed"			, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Fitness.Movement				); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Movement Speed"		, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Fitness.Reflexes				); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Reflexes"				, formattedGauge);
	sprintf_s(formattedGauge, "%i"		, agentFinalPoints.Fitness.Sight				); printfToGrid(display, offsetY++, offsetX, ::klib::SCREEN_LEFT, formatAgentPoints, "Sight"				, formattedGauge);

	const SEntityPoints							& agentBasePoints				= character.Points;
	sprintf_s(formattedGauge, "%lli"	, agentBasePoints.Coins							); printfToGrid(display, ++offsetY, offsetX, ::klib::SCREEN_LEFT, formatAgentCoins, "- Coins in wallet"	, formattedGauge); valueToGrid(textAttributes, offsetY, offsetX+23, ::klib::SCREEN_LEFT, &(color = ::klib::ASCII_COLOR_INDEX_ORANGE), 1, 11);	//
	sprintf_s(formattedGauge, "%lli"	, agentFinalPoints.Coins						); printfToGrid(display, ++offsetY, offsetX, ::klib::SCREEN_LEFT, formatAgentCoins, "- Coins per turn"	, formattedGauge); valueToGrid(textAttributes, offsetY, offsetX+23, ::klib::SCREEN_LEFT, &(color = (agentFinalPoints.Coins >= 0) ? ::klib::ASCII_COLOR_INDEX_ORANGE : ::klib::ASCII_COLOR_INDEX_RED), 1, 11);	//
	sprintf_s(formattedGauge, "%lli"	, agentBasePoints.CostMaintenance				); printfToGrid(display, ++offsetY, offsetX, ::klib::SCREEN_LEFT, formatAgentCoins, "- Salary"			, formattedGauge); valueToGrid(textAttributes, offsetY, offsetX+23, ::klib::SCREEN_LEFT, &(color = ::klib::ASCII_COLOR_INDEX_ORANGE), 1, 11);	//
	sprintf_s(formattedGauge, "%lli"	, agentFinalPoints.CostMaintenance				); printfToGrid(display, ++offsetY, offsetX, ::klib::SCREEN_LEFT, formatAgentCoins, "- Total Cost"		, formattedGauge); valueToGrid(textAttributes, offsetY, offsetX+23, ::klib::SCREEN_LEFT, &(color = ::klib::ASCII_COLOR_INDEX_ORANGE), 1, 11);
}

void									klib::displayAgentSlot					(const ::klib::SEntityTables & tables, ::gpk::gchar display, ::gpk::gu16 textAttributes, ::gpk::s2_t offsetY, ::gpk::s2_t offsetX, ::gpk::s2_t agentIndex, CCharacter& character, ::gpk::b8_t bShort, ::gpk::u1_t color)	{
	if( bShort )
		::displayResumedAgentSlot		(tables, display, textAttributes, offsetY, offsetX, agentIndex, character);
	else
		::klib::displayDetailedAgentSlot	(tables, display, textAttributes, offsetY, offsetX, character, color);
}

void									klib::drawSquadSlots					(SGame& instanceGame)																																						{
	::gpk::rt<::gpk::sc_t, ::gpk::u1_t>		& display								= instanceGame.GlobalDisplay.Screen;
	static const ::gpk::s2_t						slotWidth								= display.metrics().x / ::klib::MAX_AGENT_COLUMNS;
	static const ::gpk::s2_t						slotRowSpace							= 30;// display.Depth / (MAX_AGENT_ROWS);

	static const ::gpk::s2_t						offsetYBase								= 1;
	static const ::gpk::s2_t						offsetXBase								= 1;

	SGamePlayer									& player								= instanceGame.Players[PLAYER_INDEX_USER];
	::gpk::s2_t										playerOffset							= (player.Tactical.Selection.PlayerUnit != -1) ? ::gpk::min(::gpk::max(0, (::gpk::s2_t)player.Tactical.Selection.PlayerUnit - 2), (::gpk::s2_t)player.Tactical.Squad.Agents.size() - 3) : 0;

	::gpk::b8_t										bStop									= false;
	for(::gpk::u2_t y = 0, countY = ::klib::MAX_AGENT_ROWS; y < countY; ++y) {
		for(::gpk::u2_t x = 0, countX = ::klib::MAX_AGENT_COLUMNS; x < countX; ++x)  {
			::gpk::u2_t									linearIndex								= y*countX+x;
			if(linearIndex >= player.Tactical.Squad.Size) {
				bStop									= true;
				break;
			}
			::gpk::s2_t										agentIndexOffset						= linearIndex + playerOffset;
			if(agentIndexOffset < (::gpk::s2_t)player.Tactical.Squad.Agents.size())  {
				if( player.Tactical.Squad.Agents[agentIndexOffset] != -1 )
					::displayAgentSlot(instanceGame.EntityTables, display.Color, display.DepthStencil, offsetYBase + slotRowSpace * y, offsetXBase + slotWidth * x, agentIndexOffset + 1, *player.Tactical.Army[player.Tactical.Squad.Agents[agentIndexOffset]], true);
				else
					::displayEmptySlot(display.Color.View, display.DepthStencil.View, offsetYBase + slotRowSpace * y, offsetXBase + slotWidth * x, agentIndexOffset + 1);
			}
		}
		if(bStop)
			break;
	}
}

static ::gpk::s2_t							processInput						(const ::klib::SInput& frameInput, ::gpk::s2_t actualOffsetX, ::gpk::u2_t targetHeight, ::klib::SDrawMenuState& localPersistentState, ::gpk::b8_t& bResetMenuStuff, ::gpk::b8_t& bResetTitle, ::gpk::s2_t lineOffset, ::gpk::u2_t actualOptionCount, ::gpk::u2_t pageCount, ::gpk::s2_t numberCharsAvailable, const ::gpk::s2_t noActionValue, ::gpk::b8_t disableEscKeyClose, const ::gpk::vcc& exitText)	{
	::gpk::b8_t										bMouseOverExit						= mouseOver({(::gpk::s2_t)frameInput.Mouse.Deltas.x, (::gpk::s2_t)frameInput.Mouse.Deltas.y}, {actualOffsetX - 4, (::gpk::s2_t)targetHeight-MENU_ROFFSET-1}, (::gpk::s2_t)exitText.size()+4);
	::gpk::s2_t										resultVal							= noActionValue;
	if(localPersistentState.CurrentPage < (pageCount-1) && (frameInput.Keys[VK_NEXT] || frameInput.Keys[VK_RIGHT]))
		(bResetMenuStuff = true) && ++localPersistentState.CurrentPage;
	else if(localPersistentState.CurrentPage > 0 && (frameInput.Keys[VK_PRIOR] || frameInput.Keys[VK_LEFT]))
		(bResetMenuStuff = true) && --localPersistentState.CurrentPage;
	else if(frameInput.Keys[VK_DOWN])  {		// Test down and up keys.
		++localPersistentState.CurrentOption;
		bResetMenuStuff							= true;
		if( localPersistentState.CurrentOption == (::gpk::s2_t)actualOptionCount ) {
			if(localPersistentState.CurrentPage < (pageCount-1) )
				(localPersistentState.CurrentOption = 0) && ++localPersistentState.CurrentPage;
			else
				localPersistentState.CurrentOption		= actualOptionCount-1;
		}
	}
	else if(frameInput.Keys[VK_UP]) {
		--localPersistentState.CurrentOption;
		bResetMenuStuff							= true;
		if( localPersistentState.CurrentOption < 0 ) {
			if(localPersistentState.CurrentPage > 0 )
				(localPersistentState.CurrentOption = 8) && --localPersistentState.CurrentPage;
			else
				localPersistentState.CurrentOption		= 0;
		}
	}
	else if(frameInput.Keys['0'] || frameInput.Keys[VK_NUMPAD0] || ((frameInput.Mouse.Buttons[4] || frameInput.Keys[VK_ESCAPE]) && !disableEscKeyClose) 	// Test exit request keys.
		|| (frameInput.Mouse.Buttons[0] && bMouseOverExit)
		)
	{
		bResetMenuStuff							= true;
		bResetTitle								= true;
		localPersistentState.CurrentPage		= 0;
		localPersistentState.CurrentOption		= 0;
		resultVal								= actualOptionCount;
	}
	else if(frameInput.Keys[VK_RETURN] && localPersistentState.CurrentOption != -1) {	// Test execute keys.
		bResetMenuStuff							= true;
		resultVal								= localPersistentState.CurrentOption;
	}
	else { // look if any of the options was chose from the possible inputs
		for(::gpk::u2_t i=0, count = (::gpk::u2_t)actualOptionCount; i < count; i++) {
			::gpk::b8_t											bMouseOver					= ::klib::mouseOver({(::gpk::s2_t)frameInput.Mouse.Deltas.x, (::gpk::s2_t)frameInput.Mouse.Deltas.y}, {(::gpk::s2_t)(actualOffsetX - 2), (::gpk::s2_t)(lineOffset + i)}, numberCharsAvailable + 2);
			if(bMouseOver && frameInput.Mouse.Buttons[0]) {
				bResetMenuStuff								= true;
				resultVal									= i;
				break;
			}
			if(frameInput.Keys['1'+i] || frameInput.Keys[VK_NUMPAD1+i]) {
				bResetMenuStuff								= true;
				resultVal									= i;
				break;
			}
		}
	}

	return resultVal;
}


struct SDrawMenuGlobals {
	::klib::STimer					Timer;
	::klib::SAccumulator<::gpk::f3_t>	Accumulator;
};

static SDrawMenuGlobals	drawMenu_globals = {{}, {0, 0.30}};

static	::gpk::s2_t		drawMenu
	( ::klib::SDrawMenuState				& localPersistentState
	, ::gpk::gchar							targetASCII
	, ::gpk::u1_t								* targetAttributes
	, ::gpk::s2_t								& lineOffset
	, const ::gpk::n2s2_t					mousePos
	, const ::gpk::vcc						& title
	, const ::gpk::view<const ::gpk::vcc>	& menuItems
	, const ::gpk::u2_t						actualOptionCount
	, const ::gpk::u2_t						itemOffset
	, const ::gpk::b8_t							multipage
	, const ::gpk::u2_t						pageCount
	, const ::gpk::u2_t						numberCharsAvailable
	, ::gpk::u2_t								rowWidth
	, const ::gpk::vcc						& exitText
	) {
	const ::gpk::u2_t			targetWidth											= targetASCII.metrics().x;
	const ::gpk::u2_t			targetHeight										= targetASCII.metrics().y;
	const ::gpk::s2_t			clearOffset											= (::gpk::s2_t)(targetHeight - MENU_ROFFSET - 2 - 9);

	::gpk::apod<::gpk::sc_t>		clearString											;
	clearString.resize(::gpk::max(rowWidth, 64U), ' ');
	for(::gpk::s2_t i = -2, count = (::gpk::s2_t)targetHeight-clearOffset; i<count; ++i)
		::klib::printfToRectColored(targetASCII.begin(), targetWidth, targetHeight, targetAttributes, (::klib::ASCII_COLOR_INDEX_BLACK << 4) | ::klib::ASCII_COLOR_INDEX_YELLOW, clearOffset+i, 0, ::klib::SCREEN_CENTER, "%s", clearString.begin()); // clear all lines where we're going to draw


	// Build formatted menu title
	::gpk::sc_t														titleFormat		[]									= "-- %s --";
	::gpk::sc_t														titleFormatted	[128]								= {};
	::gpk::s2_t														titleLength											= (::gpk::s2_t)sprintf_s(titleFormatted, titleFormat, title.begin());

	rowWidth												= ::gpk::max((::gpk::u2_t)titleLength, ::gpk::max((::gpk::u2_t)exitText.size()+3, rowWidth));
	const ::gpk::b8_t													bDonePrinting										= ::klib::getMessageSlow(localPersistentState.SlowTitle, titleFormatted, titleLength, drawMenu_globals.Timer.LastTimeSeconds * 4);
	::gpk::s2_t														actualOffsetX										= ::klib::lineToRect(targetASCII.begin(), targetWidth, targetHeight, lineOffset, 0, ::klib::SCREEN_CENTER, localPersistentState.SlowTitle.Message);		//"-- %s --", title.c_str() );	// Print menu title
	for(::gpk::u2_t i=0; i<rowWidth+1; i++)
		targetAttributes[lineOffset*targetWidth+actualOffsetX+i] = ::klib::ASCII_COLOR_INDEX_GREEN;

	if( !bDonePrinting )
		return 0;

	lineOffset												+= 2;

	// Print menu options
	::gpk::sc_t														formatString	[24]								= {};
	::gpk::sc_t														numberKey		[4]									= {};
	sprintf_s(formatString, "%%2.2s: %%-%u.%us", numberCharsAvailable, numberCharsAvailable);

	// Draw options
	if(drawMenu_globals.Accumulator.Value < 0.575 && localPersistentState.MenuItemAccum < actualOptionCount)
		drawMenu_globals.Accumulator.Value						= 0.575;

	actualOffsetX											= (::gpk::s2_t)(targetWidth - targetWidth / 2 - numberCharsAvailable / 2);
	for(::gpk::u2_t i = 0, count = (::gpk::u2_t)actualOptionCount; i < count; ++i) {
		if(::klib::mouseOver(mousePos, {actualOffsetX - 2, (::gpk::s2_t)(lineOffset + i)}, numberCharsAvailable + 2)) {
			localPersistentState.CurrentOption						= i;
			break;
		}
	}

	if( localPersistentState.CurrentOption >= (::gpk::s2_t)actualOptionCount )
		localPersistentState.CurrentOption						= actualOptionCount-1;

	for(::gpk::u2_t i = 0, count = (localPersistentState.MenuItemAccum < actualOptionCount) ? localPersistentState.MenuItemAccum : actualOptionCount; i < count; ++i) {
		::sprintf_s(numberKey, "%u", (::gpk::u2_t)(i+1));
		actualOffsetX											= ::klib::printfToRect(targetASCII.begin(), targetWidth, targetHeight, lineOffset, 0, ::klib::SCREEN_CENTER, formatString, numberKey, menuItems[itemOffset+i].begin());
		if(localPersistentState.CurrentOption == (::gpk::s2_t)i)
			for(::gpk::u2_t j = 0; j < rowWidth + 1; ++j)
				targetAttributes[lineOffset * targetWidth + actualOffsetX + j]	= ::klib::ASCII_COLOR_INDEX_YELLOW << 4;
		else
			for(::gpk::u2_t j = 0; j < rowWidth + 1; ++j)
				targetAttributes[lineOffset * targetWidth + actualOffsetX + j]	= ::klib::ASCII_COLOR_INDEX_YELLOW;

		++lineOffset;
	}

	// Print Exit option at the end.
	if(localPersistentState.MenuItemAccum > actualOptionCount)
		::klib::drawExitOption(targetASCII.begin(), targetAttributes, targetWidth, targetHeight, 0, ::klib::SCREEN_CENTER, formatString, exitText, localPersistentState.CurrentOption == 10);

	if(multipage)
		::klib::printMultipageHelp(targetASCII.begin(), targetWidth, targetHeight, localPersistentState.CurrentPage, pageCount, 0);
	return 0;
}

::gpk::s2_t												klib::drawMenu											(::klib::SDrawMenuState	& localPersistentState, ::gpk::gchar display, ::gpk::u1_t* targetAttributes, const ::gpk::vcc& title, const ::gpk::view_array<const ::gpk::vcc> & menuItems, const ::klib::SInput& frameInput, const ::gpk::s2_t noActionValue, ::gpk::u2_t rowWidth, ::gpk::b8_t disableEscKeyClose, const ::gpk::vcc& exitText) {
	drawMenu_globals.Timer.Frame();
	const ::gpk::u2_t												targetWidth											= display.metrics().x;
	const ::gpk::u2_t												targetHeight										= display.metrics().y;
	const ::gpk::u2_t												optionCount											= menuItems.size();
	const ::gpk::b8_t													multipage											= optionCount > 9;
	const ::gpk::u2_t												pageCount											= (::gpk::u2_t)((multipage == false) ? 1 : optionCount/9 + ((optionCount%9)?1:0));
	if( localPersistentState.CurrentPage >= pageCount )
		localPersistentState.CurrentPage = 0;
	const ::gpk::u2_t												itemOffset											= localPersistentState.CurrentPage * 9;
	const ::gpk::u2_t												actualOptionCount									= ::gpk::min(9U, (::gpk::u2_t)(optionCount - (localPersistentState.CurrentPage * 9)));
	::gpk::s2_t														lineOffset											= (::gpk::s2_t)(targetHeight - MENU_ROFFSET - 4 - ::gpk::min((::gpk::s2_t)optionCount, 9));
	//const int32_t												optionsOffset										= lineOffset;
	const ::gpk::u2_t												numberCharsAvailable								= rowWidth - 4;	// 4 is for "%2.2s: "
	::gpk::s2_t														menuOffsetX											= (::gpk::s2_t)(targetWidth / 2 - numberCharsAvailable / 2);

	::gpk::s2_t														resultVal											= noActionValue;
	if(::drawMenu(localPersistentState, display, targetAttributes, lineOffset, {(::gpk::s2_t)frameInput.Mouse.Deltas.x, (::gpk::s2_t)frameInput.Mouse.Deltas.y}, title, menuItems, actualOptionCount, itemOffset, multipage, pageCount, numberCharsAvailable, rowWidth, exitText))
		return resultVal;
	// Print page control help if multipage.

	::gpk::b8_t														bResetMenuStuff										= false;
	::gpk::b8_t														bResetTitle											= false;
	if( drawMenu_globals.Accumulator.Accumulate(drawMenu_globals.Timer.LastTimeSeconds) ) {
		if(localPersistentState.MenuItemAccum <= actualOptionCount) // Don't process keys until the menu has finished displaying
			(drawMenu_globals.Accumulator.Value = 0.575) && ++localPersistentState.MenuItemAccum;
		else {	// Process page change keys first.
			resultVal												= ::processInput(frameInput, menuOffsetX, targetHeight, localPersistentState, bResetMenuStuff, bResetTitle, lineOffset - (::gpk::s2_t)actualOptionCount, actualOptionCount, pageCount, numberCharsAvailable, -1, disableEscKeyClose, exitText);
			if(resultVal != -1) {
				if(resultVal >= (::gpk::s2_t)actualOptionCount)
					resultVal												= menuItems.size();
				else
					resultVal												+= itemOffset;
			}
		}

	}

	if(bResetMenuStuff)
		::drawMenu_globals.Accumulator.Value						= 0;

	if(bResetTitle) {
		::klib::resetCursorString(localPersistentState.SlowTitle);
		localPersistentState.MenuItemAccum						= actualOptionCount >> 1;
	}

	return resultVal;
}
