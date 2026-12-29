#ifndef _OGXM_BLUEPAD32_SCAN_POLICY_H_
#define _OGXM_BLUEPAD32_SCAN_POLICY_H_

/*  How hard the adapter searches for new Bluetooth controllers while others are connected.
 *
 *  The search shares the one CYW43 radio with the connected pads. With a Bluetooth Classic pad
 *  connected, the BLE scan kept running at 100% duty cycle (window = interval): a DS4 asked for
 *  250 reports per second delivered about 30, two at a time every 66 ms (88% lost by its own
 *  report counter); with the scan off it delivered all 250, 4 ms apart. So:
 *   - Full: no pad connected, or a slot opened less than a minute ago: the normal search (BLE
 *     scan at 100%; periodic BR/EDR inquiry 3.84 s in every 5-6 s, about 70% of the time);
 *   - Reduced: a slot still open after that minute (a lone Joy-Con waiting for its other half,
 *     or free slots with MAX_GAMEPADS > 1): BLE scan and inquiry at about 10%;
 *   - Off: every output slot in use (a Joy-Con pair is one): no inquiry, no BLE scan.
 *  With OGXM_BT_SEARCH_ONLY_WHEN_IDLE the search is Off whenever any pad is connected, except in
 *  the pairing window that holding BOOTSEL opens (OGXM_BOOTSEL_PAIRING): a full search, Classic
 *  inquiry included, until a slot is no longer free or kPairingWindowMs has passed.
 *  Page scan always stays on: a pad that knows the adapter reconnects at once whatever the search
 *  does; only pairing a new controller takes longer during the reduced search (up to ~40 s).
 */
namespace scan_policy {

    enum class Scan { Full, Reduced, Off };

    // LE scan timing in 0.625 ms units (BTstack gap_set_scan_parameters).
    constexpr unsigned kFullInterval = 48, kFullWindow = 48;         // Bluepad32's default, 100%
    constexpr unsigned kReducedInterval = 480, kReducedWindow = 48;  // 10%
    // Periodic inquiry, 1.28 s units: Bluepad32's 3 in every 4-5, reduced to 3 in every 30-31.
    constexpr int kInquiryLength = 3;
    constexpr int kFullMinPeriod = 4, kFullMaxPeriod = 5;
    constexpr int kReducedMinPeriod = 30, kReducedMaxPeriod = 31;
    // How long an open slot keeps the full search.
    constexpr unsigned kFullSearchMs = 60000;
    // How long the search runs after BOOTSEL is held (OGXM_BOOTSEL_PAIRING).
    constexpr unsigned kPairingWindowMs = 60000;

    // ms_open: how long a slot has been open with pads connected (a lone Joy-Con, free slots).
    // pairing_window: BOOTSEL was held less than kPairingWindowMs ago.
    inline Scan decide(int outputs_in_use, int max_gamepads, bool joycon_awaiting_partner, unsigned ms_open,
                       bool pairing_window = false)
    {
        if (!joycon_awaiting_partner) {
            if (outputs_in_use <= 0)
                return Scan::Full;
            if (outputs_in_use >= max_gamepads)
                return Scan::Off;
            if (pairing_window)
                return Scan::Full;
#if defined(OGXM_BT_SEARCH_ONLY_WHEN_IDLE) && OGXM_BT_SEARCH_ONLY_WHEN_IDLE
            /* Build option: no search at all while any pad is connected, so a multi-controller
             * build with free slots is as quiet as a full one. Pads that were paired before
             * still reconnect (page scan stays on); a new pad pairs while no pad is connected. */
            return Scan::Off;
#endif
        }
        return ms_open < kFullSearchMs ? Scan::Full : Scan::Reduced;
    }

} // namespace scan_policy

#endif // _OGXM_BLUEPAD32_SCAN_POLICY_H_
