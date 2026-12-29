#ifndef _SWITCH_DEVICE_H_
#define _SWITCH_DEVICE_H_

#include <cstdint>
#include <array>
#include <cstring>

#include "USBDevice/DeviceDriver/DeviceDriver.h"
#include "Descriptors/SwitchProDevice.h"
#include "USBDevice/DeviceDriver/Switch/SwitchImu.h"
#include "USBDevice/DeviceDriver/Switch/HdRumble.h"

class SwitchDevice : public DeviceDriver
{
public:
    void initialize() override;
    void process(const uint8_t idx, Gamepad& gamepad) override;
    uint16_t get_report_cb(uint8_t itf, uint8_t report_id, hid_report_type_t report_type, uint8_t* buffer, uint16_t reqlen) override;
    void set_report_cb(uint8_t itf, uint8_t report_id, hid_report_type_t report_type, uint8_t const* buffer, uint16_t bufsize) override;
    bool vendor_control_xfer_cb(uint8_t rhport, uint8_t stage, tusb_control_request_t const* request) override;
    const uint16_t* get_descriptor_string_cb(uint8_t index, uint16_t langid) override;
    const uint8_t* get_descriptor_device_cb() override;
    const uint8_t* get_hid_descriptor_report_cb(uint8_t itf) override;
    const uint8_t* get_descriptor_configuration_cb(uint8_t index) override;
    const uint8_t* get_descriptor_device_qualifier_cb() override;

private:
	/* Everything the console negotiates per controller: one Port per HID interface. */
	struct Port
	{
		std::array<uint8_t, SwitchPro::REPORT_SIZE> report{};
		SwitchPro::SwitchReport switch_report{};
		std::array<uint8_t, SwitchPro::REPORT_SIZE> pending_output{};
		bool has_pending_output = false;

		uint8_t timer = 0;
		uint32_t timestamp_ms = 0;
		uint8_t vibration_report = 0x00;
		uint8_t vibration_idx = 0;
		bool vibration_enabled = false;
		std::array<uint8_t, 6> addr{};

		/* Motion for the emulated Pro Controller (sent only after the host enables the IMU with
		 * subcommand 0x40, like the real controller). */
		bool imu_enabled = false;
		bool imu_valid = false;
		switch_imu::Sample imu_sample{};

		// Latest rumble decoded from host 0x01/0x10/0x11 output; applied in process().
		// HD rumble is stateful, so each motor keeps its own decoder.
		hd_rumble::Decoder rumble_dec_l;
		hd_rumble::Decoder rumble_dec_r;
		uint8_t rumble_l = 0;
		uint8_t rumble_r = 0;
		bool rumble_dirty = false;

		// USB init handshake: reply to 0x80 0x01 (MAC), 0x80 0x02 (handshake), 0x80 0x04/0x05 (timeout)
		std::array<uint8_t, SwitchPro::USB_INIT_REPORT_SIZE> report_81{};
		bool has_pending_81 = false;
	};

	static constexpr uint8_t PORT_COUNT = SwitchPro::CONTROLLER_COUNT;
	/* Base MAC; port n reports it with n added to the last byte, so with one controller the
	 * address is unchanged and every controller keeps the same address across restarts. */
	static constexpr std::array<uint8_t, 6> BASE_ADDR = { 0x7C, 0xBB, 0x8A, 0x12, 0x34, 0x56 };

	Port* port_for(uint8_t itf) { return itf < PORT_COUNT ? &ports_[itf] : nullptr; }

	void gamepad_to_switch_report(const Gamepad::PadIn& gp_in, SwitchPro::SwitchReport& out);
	void build_standard_report(Port& port);
	void build_subcommand_reply(Port& port);
	void set_timer(Port& port);
	/** Decode HD rumble from a console output report into the port's rumble_l/rumble_r. */
	void parse_host_rumble(Port& port, uint8_t report_id, uint8_t const* buffer, uint16_t bufsize);

	std::array<Port, PORT_COUNT> ports_{};
};

#endif
