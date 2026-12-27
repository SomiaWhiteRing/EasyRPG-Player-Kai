/*
 * This file is part of EasyRPG Player.
 *
 * EasyRPG Player is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * EasyRPG Player is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with EasyRPG Player. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef EP_GAME_INTERPRETER_H
#define EP_GAME_INTERPRETER_H

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include "async_handler.h"
#include "game_character.h"
#include "game_netplay.h"
#include "game_actor.h"
#include "game_interpreter_shared.h"
#include <lcf/dbarray.h>
#include <lcf/rpg/fwd.h>
#include <lcf/rpg/eventcommand.h>
#include "system.h"
#include <lcf/rpg/saveeventexecstate.h>
#include <lcf/flag_set.h>
#include "async_op.h"
#include <optional>

class Game_Event;
class Game_CommonEvent;
class PendingMessage;
namespace ManiacTextPicture { struct Operation; }


using InterpreterPush = std::tuple<InterpreterExecutionType, InterpreterEventType>;

/**
 * Game_Interpreter class
 */
class Game_Interpreter : public Game_BaseInterpreterContext
{
public:
	using Cmd = lcf::rpg::EventCommand::Code;

	static Game_Interpreter& GetForegroundInterpreter();
	static AsyncOp RunManiacMessageHook(int common_event_id, std::unique_ptr<Game_Interpreter>& invocation);
	static AsyncOp ResumeManiacMessageHook(std::unique_ptr<Game_Interpreter>& invocation);

	Game_Interpreter(bool _main_flag = false);
#ifndef __EMSCRIPTEN__
	// No idea why but emscripten will complain about a missing destructor when
	// using virtual here
	virtual
#endif
	~Game_Interpreter();

	void Clear();

	bool IsRunning() const;
	int GetLoopCount() const;
	bool ReachedLoopLimit() const;

	void Update(bool reset_loop_count=true);

	void Push(std::vector<lcf::rpg::EventCommand> list, int event_id, bool decision = false, int page_id = 0) {
		PushInternal({decision ? InterpreterExecutionType::Action : InterpreterExecutionType::Call,
			InterpreterEventType::MapEvent}, std::move(list), event_id, page_id);
	}

	template<InterpreterExecutionType type_ex, InterpreterEventType type_ev>
	void Push(
		std::vector<lcf::rpg::EventCommand> _list,
		int _event_id,
		int event_page_id = 0
	);

	template<InterpreterExecutionType type_ex = InterpreterExecutionType::Call>
	void Push(Game_Event* ev);

	template<InterpreterExecutionType type_ex>
	void Push(Game_Event* ev, const lcf::rpg::EventPage* page);

	template<InterpreterExecutionType type_ex = InterpreterExecutionType::Call>
	void Push(Game_CommonEvent* ev);

	void InputButton();
	void SetupChoices(const std::vector<std::string>& choices, int indent, PendingMessage& pm);

	/**
	 * Resolves a Maniac Patch @cmd (Call Command) into the actual EventCommand it represents.
	 * If the input is not a @cmd it returns the command itself.
	 * The resolved command is shared and overwritten on subsequent calls.
	 *
	 * @param com Command to process
	 * @return com itself or a parsed Call Command
	 */

	bool ExecuteCommand();
	virtual bool ExecuteCommand(lcf::rpg::EventCommand const& com);

	/**
	 * Returns the interpreters current state information.
	 * For saving state into a save file, use GetSaveState instead.
	 */
	const lcf::rpg::SaveEventExecState& GetState() const override;

	/**
	 * Returns a SaveEventExecState needed for the savefile.
	 *
	 * @return interpreter commands stored in SaveEventCommands
	 */
	lcf::rpg::SaveEventExecState GetSaveState();

	/** @return Game_Character of the passed event_id */
	Game_Character* GetCharacter(int event_id, std::string_view origin, bool silent = false) const override;

	/** @return the event_id of the current frame */
	int GetCurrentEventId() const;

	/** @return the event_id used by "ThisEvent" in commands */
	int GetThisEventId() const override;
	int32_t ReadVariable(int id) const override;
	int ReadSwitch(int id) const override;
	std::string_view ReadString(int id) const override;
	bool IsManiacStringPresent(int id) const;

	/** @return the event_id of the event at the base of the call stack */
	int GetOriginalEventId() const;

	/**
	 * Sets the ID of the event at the base of the call stack to 0.
	 * Used by DestroyMapEvent to prevent triggering a sanity check when the event is destroyed.
	 */
	void ClearOriginalEventId();

	/** Return true if the interpreter is waiting for an async operation and needs to be resumed */
	bool IsAsyncPending();

	/** Return true if the interpreter is waiting for an async operation and needs to be resumed */
	AsyncOp GetAsyncOp() const;

	/** @return true if wait command (time or key) is active. Used by 2k3 battle system */
	bool IsWaitingForWaitCommand() const;

protected:
	static constexpr int call_stack_limit = 1000;
	static constexpr int subcommand_sentinel = 255;
	static void NormalizeSerializedManiacText(std::vector<lcf::rpg::EventCommand>& commands);

	const lcf::rpg::SaveEventExecFrame& GetFrame() const override;
	lcf::rpg::SaveEventExecFrame& GetFrame();
	const lcf::rpg::SaveEventExecFrame* GetFramePtr() const;
	lcf::rpg::SaveEventExecFrame* GetFramePtr();

	bool main_flag;
	bool maniac_message_hook = false;

	enum class ManiacDispatch { Return, Continue, Finish };
	ManiacDispatch maniac_dispatch = ManiacDispatch::Return;
	bool DispatchCommand(lcf::rpg::EventCommand const& com);
	bool ExecuteOtherCommand(lcf::rpg::EventCommand const& com);

	int loop_count = 0;
	int loop_limit = 10000;

	/**
	 * Gets strings for choice selection.
	 * This is just a helper (private) method
	 * to avoid repeating code.
	 *
	 * @param max_num_choices The number of visible choices that fit on one page.
	 */
	std::vector<std::string> GetChoices(int max_num_choices);

	/**
	 * Calculates operated value.
	 *
	 * @param operation operation (increase: 0, decrease: 1).
	 * @param operand_type operand type (0: set, 1: variable).
	 * @param operand operand (number or var ID).
	 */
	int OperateValue(int operation, int operand_type, int operand);

	/**
	 * Skips to the next option in a chain of conditional commands.
	 * Works by skipping until we hit the end or the next command
	 * with com.indent <= indent.
	 * The <= protects against broken game code which terminates without
	 * a proper conditional.
	 *
	 * @param codes which codes to check.
	 * @param indent the indentation level to check
	 */
	void SkipToNextConditional(std::initializer_list<Cmd> codes, int indent);

	/**
	 * Sets up a wait (and closes the message box)
	 */
	void SetupWait(int duration);

	/**
	 * Sets up a wait using frames (and closes the message box)
	 */
	void SetupWaitFrames(int duration);

	/**
	 * Calculates list of actors.
	 *
	 * @param mode 0: party, 1: specific actor, 2: actor referenced by variable.
	 * @param id actor ID (mode = 1) or variable ID (mode = 2).
	 */
	std::vector<Game_Actor*> GetActors(int mode, int id);

	/**
	 * When current frame finishes executing we pop the stack
	 */
	virtual bool OnFinishStackFrame();

	/**
	 * Triggers a game over when all party members are dead.
	 *
	 * @return true if game over was started.
	 */
	bool CheckGameOver();

	bool CommandOptionGeneric(lcf::rpg::EventCommand const& com, int option_sub_idx, std::initializer_list<Cmd> next);

	bool CommandShowMessage(lcf::rpg::EventCommand const& com);
	bool CommandMessageOptions(lcf::rpg::EventCommand const& com);
	bool CommandChangeFaceGraphic(lcf::rpg::EventCommand const& com);
	bool CommandShowChoices(lcf::rpg::EventCommand const& com);
	bool CommandShowChoiceOption(lcf::rpg::EventCommand const& com);
	bool CommandShowChoiceEnd(lcf::rpg::EventCommand const& com);
	bool CommandInputNumber(lcf::rpg::EventCommand const& com);
	bool CommandControlSwitches(lcf::rpg::EventCommand const& com);
	bool CommandControlVariables(lcf::rpg::EventCommand const& com);
	bool CommandControlVariablesGeneral(lcf::rpg::EventCommand const& com, int start, int end, bool resolved_maniac_target);
	bool CommandTimerOperation(lcf::rpg::EventCommand const& com);
	bool CommandChangeGold(lcf::rpg::EventCommand const& com);
	bool CommandChangeItems(lcf::rpg::EventCommand const& com);
	bool CommandChangePartyMember(lcf::rpg::EventCommand const& com);
	bool CommandChangeExp(lcf::rpg::EventCommand const& com);
	bool CommandChangeLevel(lcf::rpg::EventCommand const& com);
	bool CommandChangeParameters(lcf::rpg::EventCommand const& com);
	bool CommandChangeSkills(lcf::rpg::EventCommand const& com);
	bool CommandChangeEquipment(lcf::rpg::EventCommand const& com);
	bool CommandChangeHP(lcf::rpg::EventCommand const& com);
	bool CommandChangeSP(lcf::rpg::EventCommand const& com);
	bool CommandChangeCondition(lcf::rpg::EventCommand const& com);
	bool CommandFullHeal(lcf::rpg::EventCommand const& com);
	bool CommandSimulatedAttack(lcf::rpg::EventCommand const& com);
	bool CommandWait(lcf::rpg::EventCommand const& com);
	bool CommandPlayBGM(lcf::rpg::EventCommand const& com);
	bool CommandFadeOutBGM(lcf::rpg::EventCommand const& com);
	bool CommandPlaySound(lcf::rpg::EventCommand const& com);
	bool CommandEndEventProcessing(lcf::rpg::EventCommand const& com);
	bool CommandComment(lcf::rpg::EventCommand const& com);
	bool CommandGameOver(lcf::rpg::EventCommand const& com);
	bool CommandChangeHeroName(lcf::rpg::EventCommand const& com);
	bool CommandChangeHeroTitle(lcf::rpg::EventCommand const& com);
	bool CommandChangeSpriteAssociation(lcf::rpg::EventCommand const& com);
	bool CommandChangeActorFace(lcf::rpg::EventCommand const& com);
	bool CommandChangeVehicleGraphic(lcf::rpg::EventCommand const& com);
	bool CommandChangeSystemBGM(lcf::rpg::EventCommand const& com);
	bool CommandChangeSystemSFX(lcf::rpg::EventCommand const& com);
	bool CommandChangeSystemGraphics(lcf::rpg::EventCommand const& com);
	bool CommandChangeScreenTransitions(lcf::rpg::EventCommand const& com);
	void WriteManiacMapQueryResult(int id, int value);
	bool CommandMemorizeLocation(lcf::rpg::EventCommand const& com);
	bool CommandSetVehicleLocation(lcf::rpg::EventCommand const& com);
	bool CommandChangeEventLocation(lcf::rpg::EventCommand const& com);
	bool CommandTradeEventLocations(lcf::rpg::EventCommand const& com);
	bool CommandStoreTerrainID(lcf::rpg::EventCommand const& com);
	bool CommandStoreEventID(lcf::rpg::EventCommand const& com);
	bool CommandEraseScreen(lcf::rpg::EventCommand const& com);
	bool CommandShowScreen(lcf::rpg::EventCommand const& com);
	bool CommandTintScreen(lcf::rpg::EventCommand const& com);
	bool CommandFlashScreen(lcf::rpg::EventCommand const& com);
	bool CommandShakeScreen(lcf::rpg::EventCommand const& com);
	bool CommandWeatherEffects(lcf::rpg::EventCommand const& com);
	bool CommandShowPicture(lcf::rpg::EventCommand const& com);
	bool CommandMovePicture(lcf::rpg::EventCommand const& com);
	bool CommandErasePicture(lcf::rpg::EventCommand const& com);
	bool CommandPlayerVisibility(lcf::rpg::EventCommand const& com);
	void AppendManiacMoveAction(lcf::rpg::MoveRoute& route, const lcf::rpg::EventCommand& action);
	bool CommandMoveEvent(lcf::rpg::EventCommand const& com);
	bool CommandMemorizeBGM(lcf::rpg::EventCommand const& com);
	bool CommandPlayMemorizedBGM(lcf::rpg::EventCommand const& com);
	bool CommandKeyInputProc(lcf::rpg::EventCommand const& com);
	bool CommandChangeMapTileset(lcf::rpg::EventCommand const& com);
	bool CommandChangePBG(lcf::rpg::EventCommand const& com);
	bool CommandChangeEncounterSteps(lcf::rpg::EventCommand const& com);
	bool CommandTileSubstitution(lcf::rpg::EventCommand const& com);
	bool CommandTeleportTargets(lcf::rpg::EventCommand const& com);
	bool CommandChangeTeleportAccess(lcf::rpg::EventCommand const& com);
	bool CommandEscapeTarget(lcf::rpg::EventCommand const& com);
	bool CommandChangeEscapeAccess(lcf::rpg::EventCommand const& com);
	bool CommandChangeSaveAccess(lcf::rpg::EventCommand const& com);
	bool CommandChangeMainMenuAccess(lcf::rpg::EventCommand const& com);
	bool CommandConditionalBranch(lcf::rpg::EventCommand const& com);
	bool CompleteConditionalBranch(lcf::rpg::EventCommand const& com, bool result, bool maniac);
	bool SkipManiacMapBattleBranch(lcf::rpg::EventCommand const& com, bool enter_else);
	bool CommandElseBranch(lcf::rpg::EventCommand const& com);
	bool CommandEndBranch(lcf::rpg::EventCommand const& com);
	bool CommandJumpToLabel(lcf::rpg::EventCommand const& com);
	bool CommandLoop(lcf::rpg::EventCommand const& com);
	bool CommandManiacLoop(lcf::rpg::EventCommand const& com, bool end);
	bool CommandBreakLoop(lcf::rpg::EventCommand const& com);
	bool CommandEndLoop(lcf::rpg::EventCommand const& com);
	bool CommandEraseEvent(lcf::rpg::EventCommand const& com);
	bool CommandCallEvent(lcf::rpg::EventCommand const& com);
	bool CommandManiacCallCommonEvent(lcf::rpg::EventCommand const& com);
	bool CommandManiacSelfvar(lcf::rpg::EventCommand const& com);
	bool CommandReturnToTitleScreen(lcf::rpg::EventCommand const& com);
	bool CommandChangeClass(lcf::rpg::EventCommand const& com);
	bool CommandChangeBattleCommands(lcf::rpg::EventCommand const& com);
	bool CommandExitGame(lcf::rpg::EventCommand const& com);
	bool CommandToggleFullscreen(lcf::rpg::EventCommand const& com);
	bool CommandOpenVideoOptions(lcf::rpg::EventCommand const& com);
	bool CommandManiacGetSaveInfo(lcf::rpg::EventCommand const& com);
	bool CommandManiacSave(lcf::rpg::EventCommand const& com);
	bool CommandManiacLoad(lcf::rpg::EventCommand const& com);
	bool CommandManiacEndLoadProcess(lcf::rpg::EventCommand const& com);
	bool CommandManiacGetMousePosition(lcf::rpg::EventCommand const& com);
	bool CommandManiacSetMousePosition(lcf::rpg::EventCommand const& com);
	bool CommandManiacShowStringPicture(lcf::rpg::EventCommand const& com);
	bool CommandManiacGetPictureInfo(lcf::rpg::EventCommand const& com);
	bool CommandManiacControlVarArray(lcf::rpg::EventCommand const& com);
	bool CommandManiacKeyInputProcEx(lcf::rpg::EventCommand const& com);
	bool CommandManiacRewriteMap(lcf::rpg::EventCommand const& com);
	bool CommandManiacControlGlobalSave(lcf::rpg::EventCommand const& com);
	bool CommandManiacChangePictureId(lcf::rpg::EventCommand const& com);
	bool CommandManiacDrawTileOnPicture(lcf::rpg::EventCommand const& com);
	bool CommandManiacEditPicture(lcf::rpg::EventCommand const& com);
	bool CommandManiacWritePicture(lcf::rpg::EventCommand const& com);
	bool CommandManiacControlTextProcessing(lcf::rpg::EventCommand const& com);
	bool CommandManiacZoomScreen(lcf::rpg::EventCommand const& com);
	bool CommandManiacJavaScript(lcf::rpg::EventCommand const& com);
	bool CommandManiacConsole(lcf::rpg::EventCommand const& com);
	bool CommandManiacChangeTroopMember(lcf::rpg::EventCommand const& com);
	bool CommandManiacControlMediaOption(lcf::rpg::EventCommand const& com);
	bool CommandManiacSetGameOption(lcf::rpg::EventCommand const& com);
	bool CommandManiacControlStrings(lcf::rpg::EventCommand const& com);
	bool CommandManiacCallCommand(lcf::rpg::EventCommand const& com);
	bool CommandManiacGetGameInfo(lcf::rpg::EventCommand const& com);
	bool CommandEasyRpgSetInterpreterFlag(lcf::rpg::EventCommand const& com);
	bool CommandEasyRpgProcessJson(lcf::rpg::EventCommand const& com);
	bool CommandEasyRpgCloneMapEvent(lcf::rpg::EventCommand const& com);
	bool CommandEasyRpgDestroyMapEvent(lcf::rpg::EventCommand const& com);

	void SetSubcommandIndex(int indent, int idx);
	uint8_t& ReserveSubcommandIndex(int indent);
	int GetSubcommandIndex(int indent) const;

	void ForegroundTextPush(PendingMessage pm);
	void EndEventProcessing();

	std::optional<bool> HandleDynRpgScript(const lcf::rpg::EventCommand& com);
	std::optional<bool> HandleDestinyScript(const lcf::rpg::EventCommand& com);

	FileRequestBinding request_id;
	enum class Keys {
		eDown,
		eLeft,
		eRight,
		eUp,
		eDecision,
		eCancel,
		eShift,
		eNumbers,
		eOperators,
		// ManiacPatch
		eMouseLeft,
		eMouseRight,
		eMouseMiddle,
		eMouseScrollDown,
		eMouseScrollUp
	};

	void WriteKeyInputVariable(int id, int value);

	struct KeyInputState {
		lcf::FlagSet<Keys> keys = {};
		int variable = 0;
		int time_variable = 0;
		int wait_frames = 0;
		bool wait = false;
		bool timed = false;

		int CheckInput() const;
		void fromSave(const lcf::rpg::SaveEventExecState& save);
		void toSave(lcf::rpg::SaveEventExecState& save) const;
	};

	int ManiacBitmask(int value, int mask) const;

	lcf::rpg::SaveEventExecState _state;
	KeyInputState _keyinput;
	Game_Netplay::V2::Event netplay_event;
	AsyncOp _async_op = {};
	std::shared_ptr<ManiacTextPicture::Operation> maniac_text_picture_pending;
	std::optional<lcf::rpg::EventCommand> maniac_generated_command_pending;

private:
	/** DynRPG: a command a plugin rewrote, restored once it was executed */
	struct DynRpgRestore {
		int frame = 0;
		int index = 0;
		lcf::rpg::EventCommand original;
	};
	std::optional<DynRpgRestore> _dynrpg_restore;

	void RestoreDynRpgCommand();
	void ResetDynRpgFrames(int first_frame);

	void PushInternal(
		InterpreterPush push_info,
		std::vector<lcf::rpg::EventCommand> _list,
		int _event_id,
		int event_page_id = 0
	);

	void PushInternal(Game_Event* ev, InterpreterExecutionType ex_type);
	void PushInternal(Game_Event* ev, const lcf::rpg::EventPage* page, InterpreterExecutionType ex_type);
	void PushInternal(Game_CommonEvent* ev, InterpreterExecutionType ex_type);

	friend class Game_Interpreter_Inspector;
	friend class Game_DynRpg;
};

class Game_Interpreter_Inspector {
public:
	bool IsInActiveExcecution(Game_Event const& ev, bool background_only);

	bool IsInActiveExcecution(Game_CommonEvent const& ce, bool background_only);

	lcf::rpg::SaveEventExecState const& GetForegroundExecState();
	lcf::rpg::SaveEventExecState& GetForegroundExecStateUnsafe();

	lcf::rpg::SaveEventExecState const& GetExecState(Game_Event const& ev);
	lcf::rpg::SaveEventExecState const& GetExecState(Game_CommonEvent const& ce);

	lcf::rpg::SaveEventExecState& GetExecStateUnsafe(Game_Event& ev);
	lcf::rpg::SaveEventExecState& GetExecStateUnsafe(Game_CommonEvent& ce);
};

template<InterpreterExecutionType type_ex, InterpreterEventType type_ev>
inline void Game_Interpreter::Push(std::vector<lcf::rpg::EventCommand> _list, int _event_id, int event_page_id) {
	PushInternal({ type_ex, type_ev }, std::move(_list), _event_id, event_page_id);
}

template<InterpreterExecutionType type_ex>
inline void Game_Interpreter::Push(Game_Event* ev) {
	static_assert(type_ex <= InterpreterExecutionType::Call || type_ex == InterpreterExecutionType::DebugCall, "Unexpected ExecutionType for MapEvent");
	PushInternal(ev, type_ex);
}

template<InterpreterExecutionType type_ex>
inline void Game_Interpreter::Push(Game_Event* ev, const lcf::rpg::EventPage* page) {
	static_assert(type_ex <= InterpreterExecutionType::Call || type_ex == InterpreterExecutionType::DebugCall, "Unexpected ExecutionType for MapEvent");
	PushInternal(ev, page, type_ex);
}

template<InterpreterExecutionType type_ex>
inline void Game_Interpreter::Push(Game_CommonEvent* ev) {
	static_assert(type_ex == InterpreterExecutionType::AutoStart || type_ex == InterpreterExecutionType::Parallel
		|| type_ex == InterpreterExecutionType::Call || type_ex == InterpreterExecutionType::DeathHandler
		|| type_ex == InterpreterExecutionType::DebugCall || type_ex == InterpreterExecutionType::ManiacHook, "Unexpected ExecutionType for CommonEvent"
	);
	PushInternal(ev, type_ex);
}

inline const lcf::rpg::SaveEventExecFrame* Game_Interpreter::GetFramePtr() const {
	return !_state.stack.empty() ? &_state.stack.back() : nullptr;
}

inline lcf::rpg::SaveEventExecFrame* Game_Interpreter::GetFramePtr() {
	return !_state.stack.empty() ? &_state.stack.back() : nullptr;
}

inline const lcf::rpg::SaveEventExecFrame& Game_Interpreter::GetFrame() const {
	auto* frame = GetFramePtr();
	assert(frame);
	return *frame;
}

inline lcf::rpg::SaveEventExecFrame& Game_Interpreter::GetFrame() {
	auto* frame = GetFramePtr();
	assert(frame);
	return *frame;
}


inline int Game_Interpreter::GetCurrentEventId() const {
	return !_state.stack.empty() ? _state.stack.back().event_id : 0;
}

inline int Game_Interpreter::GetOriginalEventId() const {
	return !_state.stack.empty() ? _state.stack.front().event_id : 0;
}

inline void Game_Interpreter::ClearOriginalEventId() {
	if (!_state.stack.empty()) {
		_state.stack.front().event_id = 0;
	}
}

inline int Game_Interpreter::GetLoopCount() const {
	return loop_count;
}

inline bool Game_Interpreter::IsAsyncPending() {
	return GetAsyncOp().IsActive();
}

inline AsyncOp Game_Interpreter::GetAsyncOp() const {
	return _async_op;
}

#endif
