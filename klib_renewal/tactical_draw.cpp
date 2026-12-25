#include "tactical_draw.h"

void									klib::boardToDisplay			(::klib::SGame& instanceGame, const STacticalBoard& board, ::gpk::gchar display, ::gpk::gu16 textAttributes, ::gpk::s0_t indexBoardPlayer, TEAM_TYPE teamId, const SPlayerSelection& selection, ::gpk::b8_t bFogOfWar)	{
	const STacticalInfo							& tacticalInfo			= instanceGame.TacticalInfo;
	const STacticalSetup						& tacticalSetup			= tacticalInfo.Setup;

	static const ::gpk::s2_t						maxSwaps				= 32;
	static ::gpk::b8_t									bSwaps[maxSwaps]		= {false};
	static ::gpk::s0_t								swapCounter				= 0;

	::gpk::u2_t									y						= 0;
	for(::gpk::u2_t z = 0; z < board.Tiles.Terrain.Geometry.metrics().y; ++z) {
	for(::gpk::u2_t x = 0; x < board.Tiles.Terrain.Geometry.metrics().x; ++x) {
		::gpk::s2_t										topologyHeight			= board.Tiles.Terrain.Topology[z][x].Smooth + board.Tiles.Terrain.Topology[z][x].Sharp;
		::gpk::f2_t										cornerHeight[4]			= {};
		::memcpy(cornerHeight, board.Tiles.Terrain.Geometry[z][x].fHeight, sizeof(::gpk::f2_t)*4);
		::gpk::n3<::gpk::s2_t>						currentCoord			= {(::gpk::s2_t)x, (::gpk::s2_t)y, (::gpk::s2_t)z};
		::gpk::b8_t										bInRange				= false;
		::gpk::f3_t										initialSight			= 0.0;
		::gpk::f3_t										finalSight				= 0.0;
		::gpk::n3f2_t						currentTilePos			= currentCoord.Cast<::gpk::f2_t>();

		if(false == bFogOfWar)
			bInRange								= true;
		else {
			for(::gpk::u2_t iTacticalPlayer = 0, playerCount = tacticalInfo.Setup.TotalPlayers; iTacticalPlayer < playerCount; ++iTacticalPlayer) {
				if(tacticalSetup.Players[iTacticalPlayer] == (::klib::PLAYER_INDEX)-1)
					continue;

				if(tacticalSetup.TeamPerPlayer[iTacticalPlayer] != teamId)
					continue;

				::klib::STacticalPlayer								& currentPlayer			= instanceGame.Players[tacticalSetup.Players[iTacticalPlayer]].Tactical;

				for(::gpk::u2_t iAgent = 0, agentCount = tacticalSetup.SquadSize[iTacticalPlayer]; iAgent < agentCount; ++iAgent) {
					if(currentPlayer.Squad.Agents[iAgent] == -1)
						continue;

					CCharacter									& playerAgent			= *currentPlayer.Army[currentPlayer.Squad.Agents[iAgent]];
					if(false == playerAgent.IsAlive())
						continue;

					::gpk::n3<::gpk::s2_t>						coordPlayer				= playerAgent.Position;
					::gpk::n3f2_t						distance				= currentTilePos - coordPlayer.Cast<::gpk::f2_t>();;

					SEntityPoints								playerAgentPoints		= playerAgent.FinalPoints	;
					SEntityFlags								playerAgentFlags		= playerAgent.FinalFlags	;

					initialSight							= (playerAgentPoints.Fitness.Sight+SIGHT_OFFSET);
					finalSight								= ::klib::getFinalSight(initialSight, playerAgent);

					if(distance.Length() < finalSight) {
						bInRange								= true;
						break;
					}
				}
				if(bInRange)
					break;
			}
		}

		if(false == bInRange)
			continue;

		if(board.Tiles.Entities.Agents[z][x].PlayerIndex != -1) {
			::gpk::s2_t											agentIndex					= board.Tiles.Entities.Agents[z][x].AgentIndex;
			::gpk::s2_t											cellPlayerIndex				= board.Tiles.Entities.Agents[z][x].PlayerIndex;

			::gpk::b8_t											bIsAlly						= tacticalInfo.Setup.TeamPerPlayer[indexBoardPlayer] == tacticalInfo.Setup.TeamPerPlayer[cellPlayerIndex];
			display[z][x]								= ::klib::ascii_face[bIsAlly ? FACE_BLACK : FACE_WHITE];
			//target.Screen.Cells[z][x] = std::to_string(agentIndex+1)[0];


			::gpk::b8_t											bIsSelected
				=  (cellPlayerIndex == indexBoardPlayer			&& board.Tiles.Entities.Agents[z][x].AgentIndex == selection.PlayerUnit)
				|| (cellPlayerIndex == selection.TargetPlayer	&& board.Tiles.Entities.Agents[z][x].AgentIndex == selection.TargetUnit)
				;
			const STacticalPlayer							& boardPlayer				= instanceGame.Players[tacticalInfo.Setup.Players[cellPlayerIndex]].Tactical;
			const SCharacter								& agent						= *boardPlayer.Army[boardPlayer.Squad.Agents[agentIndex]];
			::gpk::u1_t										color						= ::klib::ASCII_COLOR_INDEX_BLACK;
			if(agent.IsAlive()) {
				::gpk::f3_t fractionLife		= agent.Points.LifeCurrent.Health / (::gpk::f3_t)agent.FinalPoints.LifeMax.Health;
				color = (::gpk::s0_t)getPlayerColor(tacticalInfo, boardPlayer, (::gpk::s0_t)cellPlayerIndex, indexBoardPlayer, bSwaps[4] && bIsSelected);
				if(agent.ActiveBonus.Status.Status && bSwaps[1])
					color = getStatusColor(agent.ActiveBonus.Status.Status, bSwaps[3], color);

				if(bSwaps[5] && fractionLife < 0.25) {
					display[z][x] = ::klib::ascii_fraction[1];
					color = bSwaps[0] ? color : ::klib::ASCII_COLOR_INDEX_RED;
				}
				else if(bSwaps[5] && fractionLife < 0.5) {
					display[z][x] = ::klib::ascii_fraction[2];
					color = bSwaps[0] ? color : ::klib::ASCII_COLOR_INDEX_YELLOW;
				}
				else {
					::gpk::b8_t				bIsMale				= agent.Flags.Tech.Gender == ::klib::GENDER_MALE;
					::gpk::b8_t				bIsHermaphrodite	= agent.Flags.Tech.Gender == ::klib::GENDER_HERMAPHRODITE;
					display[z][x] = ::klib::ascii_gender[bIsMale ? MALE : bIsHermaphrodite ? HERMAPHRODITE : FEMALE];
				}
			}
			else if(bSwaps[4] && tacticalInfo.HasDrops(currentCoord))
				color = ::klib::ASCII_COLOR_INDEX_DARKYELLOW;

			textAttributes[z][x] |= color;
		}
		else if( board.Shots.Coords.find(currentCoord) != -1) {
			static const ::gpk::f2_t GAME_EPSILON = 0.000001f;
			::gpk::sc_t						bulletAscii		= '*';
			::gpk::u1_t					bulletColor		= bSwaps[2] ? ::klib::ASCII_COLOR_INDEX_DARKGREY : ::klib::ASCII_COLOR_INDEX_DARKGREY;
			for(::gpk::u2_t iBullet=0, bulletCount = board.Shots.Bullet.size(); iBullet < bulletCount; ++iBullet) {
				const SBullet				& bullet		= board.Shots.Bullet[iBullet];
				if(bullet.Points.StatusInflict)
					bulletColor = getStatusColor(bullet.Points.StatusInflict, bSwaps[2], bulletColor);

				if(::gpk::bit_true(bullet.Points.Tech.ProjectileClass, PROJECTILE_CLASS_ROCKET))
					bulletAscii = 0x0F; // bigger asterisk
				else if(::gpk::bit_false(bullet.Points.Tech.ProjectileClass, PROJECTILE_CLASS_SHELL)) {
					const ::gpk::n2<::gpk::f2_t> dirVector = {bullet.Direction.x, bullet.Direction.z};
					if( ( dirVector.x < (-GAME_EPSILON) && dirVector.y < (-GAME_EPSILON) )
						|| ( dirVector.x > GAME_EPSILON && dirVector.y > GAME_EPSILON )
						)
						bulletAscii = '\\'; // draw the enemy as an ascii character
					else if( ( dirVector.x < (-GAME_EPSILON) && dirVector.y > GAME_EPSILON )
						|| ( dirVector.x > GAME_EPSILON && dirVector.y < (-GAME_EPSILON) )
						)
						bulletAscii = '/'; // draw the enemy as an ascii character
					else if( dirVector.x < (-GAME_EPSILON) || dirVector.x > GAME_EPSILON )
						bulletAscii = '-'; // draw the enemy as an ascii character
					else
						bulletAscii = '|'; // draw the enemy as an ascii character
				}
			}
			display			[z][x] = bulletAscii;
			textAttributes	[z][x] |= bulletColor;
		}
		else if( board.Tiles.Entities.Coins[z][x] !=  0)	{
			display			[z][x] = ::klib::ascii_cards[DECK_DIAMONDS];
			textAttributes	[z][x] |= bSwaps[6] ? ::klib::ASCII_COLOR_INDEX_DARKYELLOW : ::klib::ASCII_COLOR_INDEX_ORANGE;
		}
		else if(board.Tiles.Entities.Props[z][x].Definition != -1) {
			static const ::gpk::view_const_string chestLabel	= "Chest";
			static const ::gpk::view_const_string wallLabel		= "Wall";
			if(chestLabel == instanceGame.EntityTables.StageProp.Definitions[board.Tiles.Entities.Props[z][x].Definition].Name) {
				display			[z][x] = ::klib::ascii_cards[DECK_CLUBS];
				textAttributes	[z][x] |= bSwaps[10] ? ::klib::ASCII_COLOR_INDEX_YELLOW : ::klib::ASCII_COLOR_INDEX_BLACK;
			}
			else if(wallLabel == instanceGame.EntityTables.StageProp.Definitions[board.Tiles.Entities.Props[z][x].Definition].Name){
				display			[z][x] = ::klib::getASCIIWall(instanceGame.EntityTables.StageProp.Definitions, {board.Tiles.Entities.Props.Texels.begin(), board.Tiles.Entities.Props.metrics()}, x, z);
				textAttributes	[z][x] |= ::klib::ASCII_COLOR_INDEX_BLACK;
			}
			else {
				display			[z][x] = instanceGame.EntityTables.StageProp.Definitions[board.Tiles.Entities.Props[z][x].Definition].Name[0];
				textAttributes	[z][x] |= ::klib::ASCII_COLOR_INDEX_BLACK;
			}
			if(board.Tiles.Entities.Props[z][x].Level == -1)
				textAttributes[z][x] |= ::klib::ASCII_COLOR_INDEX_DARKGREY;
		}
		else if(topologyHeight || cornerHeight[0] || cornerHeight[1] || cornerHeight[2] || cornerHeight[3]) {
			// I suppose this chooses a color depending on the slope between tile corners.
				 if(cornerHeight[0]	<	cornerHeight[3] && cornerHeight[0]	<	cornerHeight[1] && cornerHeight[0]	<	cornerHeight[2]) { display[z][x] = -80; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN	<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }
			else if(cornerHeight[1]	<	cornerHeight[0] && cornerHeight[1]	<	cornerHeight[3] && cornerHeight[1]	<	cornerHeight[2]) { display[z][x] = -78; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN	<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }
			else if(cornerHeight[2]	<	cornerHeight[0] && cornerHeight[2]	<	cornerHeight[1] && cornerHeight[2]	<	cornerHeight[3]) { display[z][x] = -80; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN		<< 4 | 0					; }
			else if(cornerHeight[3]	<	cornerHeight[0] && cornerHeight[3]	<	cornerHeight[1] && cornerHeight[3]	<	cornerHeight[2]) { display[z][x] = -79; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN		<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }

			else if(cornerHeight[0]	>	cornerHeight[3] && cornerHeight[0]	>	cornerHeight[1] && cornerHeight[0]	>	cornerHeight[2]) { display[z][x] = -80; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN	<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }
			else if(cornerHeight[1]	>	cornerHeight[0] && cornerHeight[1]	>	cornerHeight[3] && cornerHeight[1]	>	cornerHeight[2]) { display[z][x] = -78; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN	<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }
			else if(cornerHeight[2]	>	cornerHeight[0] && cornerHeight[2]	>	cornerHeight[1] && cornerHeight[2]	>	cornerHeight[3]) { display[z][x] = -80; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN		<< 4 | 0					; }
			else if(cornerHeight[3]	>	cornerHeight[0] && cornerHeight[3]	>	cornerHeight[1] && cornerHeight[3]	>	cornerHeight[2]) { display[z][x] = -79; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN		<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }
			///----------------------
			else if(cornerHeight[0]	>	cornerHeight[3] && cornerHeight[0]	<	cornerHeight[1] && cornerHeight[0]	<	cornerHeight[2]) { display[z][x] = -80; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN	<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }
			else if(cornerHeight[1]	>	cornerHeight[0] && cornerHeight[1]	<	cornerHeight[3] && cornerHeight[1]	<	cornerHeight[2]) { display[z][x] = -78; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN	<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }
			else if(cornerHeight[2]	>	cornerHeight[0] && cornerHeight[2]	<	cornerHeight[1] && cornerHeight[2]	<	cornerHeight[3]) { display[z][x] = -80; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN		<< 4 | 0					; }
			else if(cornerHeight[3]	>	cornerHeight[0] && cornerHeight[3]	<	cornerHeight[1] && cornerHeight[3]	<	cornerHeight[2]) { display[z][x] = -79; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN		<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }

			else if(cornerHeight[0]	<	cornerHeight[3] && cornerHeight[0]	>	cornerHeight[1] && cornerHeight[0]	<	cornerHeight[2]) { display[z][x] = -80; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN	<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }
			else if(cornerHeight[1]	<	cornerHeight[0] && cornerHeight[1]	>	cornerHeight[3] && cornerHeight[1]	<	cornerHeight[2]) { display[z][x] = -78; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN	<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }
			else if(cornerHeight[2]	<	cornerHeight[0] && cornerHeight[2]	>	cornerHeight[1] && cornerHeight[2]	<	cornerHeight[3]) { display[z][x] = -80; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN		<< 4 | 0					; }
			else if(cornerHeight[3]	<	cornerHeight[0] && cornerHeight[3]	>	cornerHeight[1] && cornerHeight[3]	<	cornerHeight[2]) { display[z][x] = -79; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN		<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }

			else if(cornerHeight[0]	<	cornerHeight[3] && cornerHeight[0]	<	cornerHeight[1] && cornerHeight[0]	>	cornerHeight[2]) { display[z][x] = -80; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN	<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }
			else if(cornerHeight[1]	<	cornerHeight[0] && cornerHeight[1]	<	cornerHeight[3] && cornerHeight[1]	>	cornerHeight[2]) { display[z][x] = -78; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN	<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }
			else if(cornerHeight[2]	<	cornerHeight[0] && cornerHeight[2]	<	cornerHeight[1] && cornerHeight[2]	>	cornerHeight[3]) { display[z][x] = -80; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN		<< 4 | 0					; }
			else if(cornerHeight[3]	<	cornerHeight[0] && cornerHeight[3]	<	cornerHeight[1] && cornerHeight[3]	>	cornerHeight[2]) { display[z][x] = -79; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN		<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }
			///----------------------
			else if(cornerHeight[0]	>	cornerHeight[3] && cornerHeight[0]	<	cornerHeight[1] && cornerHeight[0]	>	cornerHeight[2]) { display[z][x] = -80; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN	<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }
			else if(cornerHeight[1]	>	cornerHeight[0] && cornerHeight[1]	<	cornerHeight[3] && cornerHeight[1]	>	cornerHeight[2]) { display[z][x] = -78; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN	<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }
			else if(cornerHeight[2]	>	cornerHeight[0] && cornerHeight[2]	<	cornerHeight[1] && cornerHeight[2]	>	cornerHeight[3]) { display[z][x] = -80; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN		<< 4 | 0					; }
			else if(cornerHeight[3]	>	cornerHeight[0] && cornerHeight[3]	<	cornerHeight[1] && cornerHeight[3]	>	cornerHeight[2]) { display[z][x] = -79; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN		<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }

			else if(cornerHeight[0]	>	cornerHeight[3] && cornerHeight[0]	>	cornerHeight[1] && cornerHeight[0]	<	cornerHeight[2]) { display[z][x] = -80; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN	<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }
			else if(cornerHeight[1]	>	cornerHeight[0] && cornerHeight[1]	>	cornerHeight[3] && cornerHeight[1]	<	cornerHeight[2]) { display[z][x] = -78; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN	<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }
			else if(cornerHeight[2]	>	cornerHeight[0] && cornerHeight[2]	>	cornerHeight[1] && cornerHeight[2]	<	cornerHeight[3]) { display[z][x] = -80; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN		<< 4 | 0					; }
			else if(cornerHeight[3]	>	cornerHeight[0] && cornerHeight[3]	>	cornerHeight[1] && cornerHeight[3]	<	cornerHeight[2]) { display[z][x] = -79; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN		<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }

			else if(cornerHeight[0]	<	cornerHeight[3] && cornerHeight[0]	>	cornerHeight[1] && cornerHeight[0]	>	cornerHeight[2]) { display[z][x] = -80; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN	<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }
			else if(cornerHeight[1]	<	cornerHeight[0] && cornerHeight[1]	>	cornerHeight[3] && cornerHeight[1]	>	cornerHeight[2]) { display[z][x] = -78; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN	<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }
			else if(cornerHeight[2]	<	cornerHeight[0] && cornerHeight[2]	>	cornerHeight[1] && cornerHeight[2]	>	cornerHeight[3]) { display[z][x] = -80; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN		<< 4 | 0					; }
			else if(cornerHeight[3]	<	cornerHeight[0] && cornerHeight[3]	>	cornerHeight[1] && cornerHeight[3]	>	cornerHeight[2]) { display[z][x] = -79; textAttributes[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN		<< 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY		; }

			//	 if(cornerHeight[0]	<	cornerHeight[1])	{	target.Screen.Cells[z][x] = -78; target.Screen.DepthStencil.Cells[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN << 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY; }
			//else if(cornerHeight[0]	<	cornerHeight[2])	{	target.Screen.Cells[z][x] = -79; target.Screen.DepthStencil.Cells[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN << 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY; }
			//else if(cornerHeight[1]	<	cornerHeight[3])	{	target.Screen.Cells[z][x] = -80; target.Screen.DepthStencil.Cells[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN << 4 | ::klib::ASCII_COLOR_INDEX_DARKGREY; }
			//else if(cornerHeight[2]	<	cornerHeight[3])	{	target.Screen.Cells[z][x] = -80; target.Screen.DepthStencil.Cells[z][x] = ::klib::ASCII_COLOR_INDEX_GREEN << 4 | COLOR_DARKGREEN; }
			//
			//else if(cornerHeight[0]	>	cornerHeight[1])	{	target.Screen.Cells[z][x] = -80; target.Screen.DepthStencil.Cells[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN << 4; }
			//else if(cornerHeight[0]	>	cornerHeight[2])	{	target.Screen.Cells[z][x] = -80; target.Screen.DepthStencil.Cells[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN << 4; }
			//else if(cornerHeight[1]	>	cornerHeight[3])	{	target.Screen.Cells[z][x] = -78; target.Screen.DepthStencil.Cells[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN << 4; }
			//else if(cornerHeight[2]	>	cornerHeight[3])	{	target.Screen.Cells[z][x] = -79; target.Screen.DepthStencil.Cells[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN << 4; }
			else
			{
				display			[z][x] = ' ';
				textAttributes	[z][x] = ::klib::ASCII_COLOR_INDEX_DARKGREEN << 4;
			}
		}
		//else if(topologyHeight)
		//{
		//	if(topologyHeight < -FULL_COVER_HEIGHT)
		//	{
		//		if(z&1) {
		//			if(x&1)	{ target.Screen.Cells[z][x] = ascii_water[(bSwaps[4]	) ? 1+(x&1) : 2-(x&1)]; target.Screen.DepthStencil.Cells[z][x] = iif(bSwaps[8]	) COLOR_BLUE		| (COLOR_DARKGREEN <<4) : COLOR_DARKBLUE	| (COLOR_DARKGREEN <<4); }
		//			else	{ target.Screen.Cells[z][x] = ascii_water[(bSwaps[5]	) ? 1+(x&1) : 2-(x&1)]; target.Screen.DepthStencil.Cells[z][x] = iif(bSwaps[9]	) COLOR_DARKBLUE	| (COLOR_DARKGREEN <<4) : COLOR_BLUE		| (COLOR_DARKGREEN <<4); }
		//		}
		//		else {
		//			if(x&1)	{ target.Screen.Cells[z][x] = ascii_water[(bSwaps[6]	) ? 2-(x&1) : 1+(x&1)]; target.Screen.DepthStencil.Cells[z][x] = iif(bSwaps[2]	) COLOR_DARKBLUE	| (COLOR_DARKGREEN  <<4) : COLOR_BLUE		| (COLOR_DARKGREEN  <<4); }
		//			else	{ target.Screen.Cells[z][x] = ascii_water[(bSwaps[7]	) ? 2-(x&1) : 1+(x&1)]; target.Screen.DepthStencil.Cells[z][x] = iif(bSwaps[3]	) COLOR_BLUE		| (COLOR_DARKGREEN  <<4) : COLOR_DARKBLUE	| (COLOR_DARKGREEN  <<4); }
		//		}
		//	}
		//	else if(topologyHeight >= FULL_COVER_HEIGHT		)	{ target.Screen.Cells[z][x] = ascii_tones[(topologyHeight == FULL_COVER_HEIGHT		) ? 1 : topologyHeight		-FULL_COVER_HEIGHT		]	; target.Screen.DepthStencil.Cells[z][x] = (COLOR_DARKBLUE	) | (COLOR_DARKGREEN	<<4)	; }
		//	else if(topologyHeight >= PARTIAL_COVER_HEIGHT	)	{ target.Screen.Cells[z][x] = ascii_tones[(topologyHeight == PARTIAL_COVER_HEIGHT	) ? 1 : topologyHeight		-PARTIAL_COVER_HEIGHT	]	; target.Screen.DepthStencil.Cells[z][x] = (COLOR_ORANGE		) | (COLOR_DARKGREEN	<<4)	; }
		//	else if(topologyHeight > 0						)	{ target.Screen.Cells[z][x] = ascii_tones[1+(topologyHeight)/3]																				; target.Screen.DepthStencil.Cells[z][x] = (COLOR_GREEN		) | (COLOR_DARKGREEN	<<4)	; }
		//	else if(topologyHeight <= -FULL_COVER_HEIGHT	)	{ target.Screen.Cells[z][x] = ascii_tones[(topologyHeight == -FULL_COVER_HEIGHT		) ? 1 : (topologyHeight*-1)	-FULL_COVER_HEIGHT		]	; target.Screen.DepthStencil.Cells[z][x] = (COLOR_DARKGREEN	) | (COLOR_BLACK		<<4)	; }
		//	else if(topologyHeight <= -PARTIAL_COVER_HEIGHT	)	{ target.Screen.Cells[z][x] = ascii_tones[(topologyHeight == -PARTIAL_COVER_HEIGHT	) ? 1 : (topologyHeight*-1)	-PARTIAL_COVER_HEIGHT	]	; target.Screen.DepthStencil.Cells[z][x] = (COLOR_DARKGREEN	) | (COLOR_DARKBLUE		<<4)	; }
		//	else if(topologyHeight < 0						)	{ target.Screen.Cells[z][x] = ascii_tones[1+(topologyHeight*-1)/3]																			; target.Screen.DepthStencil.Cells[z][x] = (COLOR_DARKGREEN	) | (COLOR_DARKGREY			<<4)	; }
		//}
		else {
			display			[z][x]	= ' ';
			textAttributes	[z][x]	= (::klib::ASCII_COLOR_INDEX_DARKGREEN << 4);
		}

		if(initialSight != finalSight)
			textAttributes[z][x]		= (textAttributes[z][x] & 0xF) | (::klib::ASCII_COLOR_INDEX_WHITE << 4);

		for(::gpk::u2_t iAOE = 0, countAOE = board.AreaOfEffect.AOE.size(); iAOE <countAOE; ++iAOE) {
			const ::klib::SAOE						& aoeInstance			= board.AreaOfEffect.AOE[iAOE];
			const ::gpk::n3<::gpk::s2_t>& aoeCell = aoeInstance.Position.Cell;
			::gpk::n3f2_t aoePos = {(::gpk::f2_t)aoeCell.x, (::gpk::f2_t)aoeCell.y, (::gpk::f2_t)aoeCell.z};
			aoePos += aoeInstance.Position.Offset;

			::gpk::b8_t failBVTest =
				 ( x < (aoePos.x - aoeInstance.RadiusOrHalfSize)
				|| y < (aoePos.y - aoeInstance.RadiusOrHalfSize)
				|| z < (aoePos.z - aoeInstance.RadiusOrHalfSize)
				) ||
				 ( x > (aoePos.x + aoeInstance.RadiusOrHalfSize)
				|| y > (aoePos.y + aoeInstance.RadiusOrHalfSize)
				|| z > (aoePos.z + aoeInstance.RadiusOrHalfSize)
				);

			if(failBVTest)
				continue;

			if((aoePos-currentTilePos).Length() <= aoeInstance.RadiusOrHalfSize) {
				if(aoeInstance.StatusInflict)
					textAttributes[z][x] = (textAttributes[z][x] & 0xF) | (getStatusColor(aoeInstance.StatusInflict, bSwaps[2], ::klib::ASCII_COLOR_INDEX_ORANGE) << 4);
				else
					textAttributes[z][x] = (textAttributes[z][x] & 0xF) | (::klib::ASCII_COLOR_INDEX_GREEN << 4);
			}
		}
		}
	}

	static ::klib::STimer						animationTimer					= {};
	static ::klib::SAccumulator<::gpk::f3_t>			animationAccum					= {0.0, 0.20};

	animationTimer.Frame();

	if( animationAccum.Accumulate(animationTimer.LastTimeSeconds) ) {
		for(::gpk::u2_t i=0; i<maxSwaps; ++i)
			if(0 == swapCounter%(i+1))
				bSwaps[i]								= !bSwaps[i];

		++swapCounter;
		animationAccum.Value					= 0;
	}
}

void									klib::drawTacticalBoard				(::klib::SGame& instanceGame, STacticalInfo& tacticalInfo, ::gpk::gchar display, ::gpk::gu16 textAttributes, ::gpk::s0_t playerIndex, TEAM_TYPE teamId, const SPlayerSelection& selection, ::gpk::b8_t bFogOfWar)			{
	::gpk::sc_t										hiddenTile						= 0;//-78;
	memset(display.begin(), hiddenTile, display.area());

	::gpk::u1_t									gridColor						= ::klib::ASCII_COLOR_INDEX_DARKGREEN << 4;
	::gpk::u3_t									gridColorPacked					= gridColor;
	gridColorPacked							|= (gridColorPacked << 16) | (gridColorPacked << 32) | (gridColorPacked << 48);
	::gpk::s2_t										widthOverColorSize				= display.metrics().x >> 2;
	for(::gpk::u2_t z = 0; z < display.metrics().y; ++z) {
		::klib::valueToGrid(textAttributes, z, 0, ::klib::SCREEN_LEFT, (::gpk::u1_t*)&gridColorPacked, 4, widthOverColorSize);
	}
	::klib::boardToDisplay(instanceGame, tacticalInfo.Board, display, textAttributes, playerIndex, teamId, selection, bFogOfWar);
}
