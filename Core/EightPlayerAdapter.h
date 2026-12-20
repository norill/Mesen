#pragma once

#include "BaseControlDevice.h"
#include "StandardController.h"

class EightPlayerAdapter : public BaseControlDevice
{
private:
	vector<std::shared_ptr<StandardController>> _controllers;
	uint32_t _stateBuffer4016 = 0;
	uint32_t _stateBuffer4017 = 0;

protected:
	void StreamState(bool saving) override
	{
		BaseControlDevice::StreamState(saving);
		Stream(_stateBuffer4016, _stateBuffer4017);

		for(auto& controller : _controllers) {
			SnapshotInfo device{ controller.get() };
			Stream(device);
		}
	}

	void InternalSetStateFromInput() override
	{
		for(auto& controller : _controllers) {
			controller->SetStateFromInput();
			controller->OnAfterSetState();
		}
	}

	void RefreshStateBuffer() override
	{
		_stateBuffer4016 = 0;
		_stateBuffer4017 = 0;

		// Each data line carries four complete 8-bit controller reports.
		// $4016 D0: players 1, 3, 5, 7.
		// $4017 D0: players 2, 4, 6, 8.
		for(uint32_t i = 0; i < _controllers.size(); i++) {
			uint32_t shift = (i / 2) * 8;
			uint32_t report = _controllers[i]->ToByte();
			if((i & 1) == 0) {
				_stateBuffer4016 |= report << shift;
			} else {
				_stateBuffer4017 |= report << shift;
			}
		}
	}

public:
	EightPlayerAdapter(std::shared_ptr<Console> console) : BaseControlDevice(console, BaseControlDevice::ExpDevicePort)
	{
		for(uint8_t i = 0; i < 8; i++) {
			_controllers.push_back(std::shared_ptr<StandardController>(
				new StandardController(console, i, console->GetSettings()->GetControllerKeys(i))
			));
		}
	}

	uint8_t ReadRAM(uint16_t addr) override
	{
		StrobeProcessRead();

		if(addr == 0x4016) {
			uint8_t output = _stateBuffer4016 & 0x01;
			_stateBuffer4016 = (_stateBuffer4016 >> 1) | 0x80000000;
			return output;
		}
		if(addr == 0x4017) {
			uint8_t output = _stateBuffer4017 & 0x01;
			_stateBuffer4017 = (_stateBuffer4017 >> 1) | 0x80000000;
			return output;
		}

		return 0;
	}

	void WriteRAM(uint16_t addr, uint8_t value) override
	{
		StrobeProcessWrite(value);
	}
};
