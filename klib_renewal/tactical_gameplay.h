#include "Game.h"

#ifndef __TACTICAL_GAMEPLAY_H__9823490273460921364098237432__
#define __TACTICAL_GAMEPLAY_H__9823490273460921364098237432__

namespace klib
{
	::gpk::b8_t moveStep				(const ::klib::SEntityTables & entityTables, ::klib::STacticalInfo & tacticalInfo, ::gpk::view<::klib::SGamePlayer> players, STacticalPlayer& player, ::gpk::s0_t playerIndex, ::gpk::s2_t agentIndex, TEAM_TYPE teamId, STacticalBoard& board, ::gpk::n3<::gpk::s2_t>& agentPosition, ::klib::SGameMessages & messages);
	void endTurn				(const ::klib::SEntityTables & entityTables, ::klib::STacticalInfo & tacticalInfo, ::gpk::view<::klib::SGamePlayer> players, ::klib::SGameMessages & messages);
	::gpk::b8_t updateCurrentPlayer	(const ::klib::SEntityTables & entityTables, ::klib::STacticalInfo & tacticalInfo, ::gpk::view<::klib::SGamePlayer> players, ::klib::SGameMessages & messages);
	void determineOutcome		(const ::klib::SEntityTables & entityTables, ::klib::STacticalInfo & tacticalInfo, ::gpk::view<::klib::SGamePlayer> players, ::klib::SGameMessages & messages, ::gpk::b8_t aborted);
	::gpk::b8_t isTacticalValid		(::klib::STacticalInfo & tacticalInfo, ::gpk::view<::klib::SGamePlayer> players);
	void handleAgentDeath		(::klib::STacticalInfo & tacticalInfo, ::gpk::view<::klib::SGamePlayer> players, ::klib::CCharacter& deadTarget, ::klib::TEAM_TYPE teamId, ::klib::SGameMessages& messages);
	void handleAgentDeath		(::klib::STacticalInfo & tacticalInfo, ::gpk::view<::klib::SGamePlayer> players, ::klib::CCharacter& deadTarget, ::klib::CCharacter& attacker, TEAM_TYPE teamId, ::klib::SGameMessages & messages);
	::gpk::b8_t isTacticalValid		(::klib::STacticalInfo & tacticalInfo, ::gpk::view<::klib::SGamePlayer> players);

	static ::gpk::s2_t												getAgentsInSight									(::klib::STacticalInfo & tacticalInfo, ::gpk::view<const ::klib::SGamePlayer> players, const ::gpk::n3<::gpk::s2_t>& origin, ::gpk::f3_t range, SAgentsReference& agentsInRange)	{
		agentsInRange												= {};
		for(::gpk::u2_t iPlayer = 0, playerCount = tacticalInfo.Setup.TotalPlayers; iPlayer < playerCount; ++iPlayer) {
			if(tacticalInfo.Setup.Players[iPlayer] == (::klib::PLAYER_INDEX)-1)
				continue;

			const ::klib::SGamePlayer											& currentPlayer										= players[tacticalInfo.Setup.Players[iPlayer]];
			for(::gpk::u2_t iAgent = 0, agentCount =  currentPlayer.Tactical.Squad.Size; iAgent < agentCount; ++iAgent) {
				if(currentPlayer.Tactical.Squad.Agents[iAgent] == -1)
					continue;

				const ::klib::CCharacter										& agent												= *currentPlayer.Tactical.Army[currentPlayer.Tactical.Squad.Agents[iAgent]];
				if(false == agent.IsAlive())
					continue;

				const ::gpk::n3<::gpk::s2_t>									& coordAgent										= agent.Position;
				const ::gpk::n3f2_t										distance											= (coordAgent-origin).Cast<::gpk::f2_t>();
				if(distance.Length() > range)
					continue;

				agentsInRange.Agents[agentsInRange.Count++]					= {tacticalInfo.Setup.TeamPerPlayer[iPlayer], (::gpk::s0_t)iPlayer, 0, (::gpk::s0_t)iAgent};
				if(agentsInRange.Count >= (::gpk::s2_t)agentsInRange.Agents.size())
					break;
			}
		}
		return agentsInRange.Count;
	}


}; //

#endif // __TACTICAL_GAMEPLAY_H__9823490273460921364098237432__
