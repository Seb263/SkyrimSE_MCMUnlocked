#include "Events.h"

namespace Events
{
	RE::BSEventNotifyControl Events::ModEventSink::ProcessEvent(const SKSE::ModCallbackEvent* event, RE::BSTEventSource<SKSE::ModCallbackEvent>*)
	{
		if (!event || !MiscUtils::IsJournalMenuOpen()) return continueEvent;

		if (event->eventName == "SKICP_inputAccepted") {
			std::string result = event->strArg.c_str();
			ModCore::Rename::RenameDone(result);
		} else if (event->eventName == "SKICP_menuAccepted") {
			int selectedIndex = static_cast<int>(event->numArg);
			ModCore::Reorder::ReorderDone(selectedIndex);
		}

		return continueEvent;
	}

	void Events::ModEventSink::ProcessInputHookTemplate(RE::BSTEventSource<RE::InputEvent*>* dispatcher, RE::InputEvent* const* eventList)
	{
		if (!dispatcher || !eventList || !*eventList || !MiscUtils::IsJournalMenuOpen()) {
			_configPanelActive = false;
			return _processInputHook(dispatcher, eventList);
		}

		if (!_configPanelCheckQueued.exchange(true)) {
			SKSE::GetTaskInterface()->AddUITask([]() {
				_configPanelActive = MiscUtils::IsConfigPanelActive();
				_configPanelCheckQueued = false;
			});
		}

		bool ctrlHeld = false;
		for (auto event = *eventList; event; event = event->next) {
			auto buttonEvent = event->AsButtonEvent();
			if (!buttonEvent || !buttonEvent->IsHeld() && !buttonEvent->IsDown()) continue;
			if (buttonEvent->GetDevice() != RE::INPUT_DEVICE::kKeyboard) continue;
			const auto id = buttonEvent->GetIDCode();
			if (id == 29 || id == 157) { // 29 = Left Ctrl, 157 = Right Ctrl (DIK codes)
				ctrlHeld = true;
				break;
			}
		}

		for (auto event = *eventList; event; event = event->next) {
			auto buttonEvent = event->AsButtonEvent();
			if (!buttonEvent || !buttonEvent->IsDown()) continue;

			if (buttonEvent->GetDevice() == RE::INPUT_DEVICE::kKeyboard) {
				const auto id = buttonEvent->GetIDCode();
				if (ctrlHeld && id == SettingsIni::iInput_ResetKey) {
					return StartAction(dispatcher, eventList, ModCore::Reset::ResetStart);
				}
				continue;
			}

			if (buttonEvent->GetDevice() != RE::INPUT_DEVICE::kMouse) continue;
			const auto id = buttonEvent->GetIDCode();

			if (id == SettingsIni::iInput_RenameKey) return StartAction(dispatcher, eventList, ModCore::Rename::RenameStart);
			if (id == SettingsIni::iInput_ReorderKey) return StartAction(dispatcher, eventList, ModCore::Reorder::ReorderStart);
		}

		_processInputHook(dispatcher, eventList);
	}

	// The action starts in a UI task that checks the panel itself; the input is swallowed when the last check (at most
	// a frame old) saw the panel active.
	void Events::ModEventSink::StartAction(RE::BSTEventSource<RE::InputEvent*>* dispatcher, RE::InputEvent* const* eventList, void (*a_start)())
	{
		SKSE::GetTaskInterface()->AddUITask([a_start]() {
			if (MiscUtils::IsConfigPanelActive()) a_start();
		});

		if (!_configPanelActive) {
			return _processInputHook(dispatcher, eventList);
		}
		constexpr RE::InputEvent* const dummy[] = { nullptr };
		_processInputHook(dispatcher, dummy);
	}
}
