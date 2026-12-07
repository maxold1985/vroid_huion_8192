HuionInkBridge v0.2 - WinTab pressure and contact diagnostic
Windows x64, MSVC, CMake. Use original Huion driver.
cmake -S . -B build -A x64
cmake --build build --config Release
build\Release\InkTest.exe
Tip should change from 0 to 1 on contact, and return to 0 on release.
Button mask is displayed to verify logical button mapping; bit zero is assumed tip.
Pressure is normalized using driver axis limits. Proximity exit resets state.
No Unity hook or injection yet. This DLL does not change VRoid behavior.
Not compiled or tested on Windows in this environment.

v0.3: experimental in-process hook. BridgeAttach(HWND, void**) requires the target window thread and a verified writable GetPointerPenInfo function-pointer slot. BridgeDetach restores the slot. No automatic loader or Unity offset is supplied. Keep DLL loaded until process exit; use only with single-threaded pen callbacks. The hook preserves native contact and maps WinTab pressure to the documented Windows range 0..1024; it does not deliver 8192 distinct levels to Unity. History API is not hooked. No fix for missing pointer-down events. Windows compilation and runtime testing pending.

v0.4: BridgeAttachPair(HWND, void** penSlot, void** historySlot) and
BridgeAttachUnity(HWND). Call on the target window thread after Unity initializes.
Automatic discovery only searches writable image sections for adjacent history/pen
pointers. Heap tables are not discovered; explicit verified slots are required.
Only newest history sample is replaced; older samples and native contact flags
are preserved. No loader is included. Detach before shutdown; do not unload
while calls may be in flight. Experimental, not compiled/tested on Windows.

v0.5: Windows x64 loader and heap table discovery.
Build with CMake/MSVC. First run InkTest.exe and validate raw pressure and tip.
Open VRoid, then run BridgeLoader.exe "exact window title" from Release.
Keep loader open while testing; Enter requests detach. Use DebugView or a debugger
to see "HuionInkBridge: attached" or failure. A sent bootstrap is not proof of attach.
The observed UnityPlayer table is at RVA 0x1eae280; both API entries are validated
before modification. Other builds may fail safely. No original file is overwritten.
This remains an experimental pressure-only bridge: no click synthesis, no full
8192-level output, and no guarantee the driver supports simultaneous WinTab/Ink.
Not compiled or tested on Windows. Close VRoid to fully remove the pinned DLL.

 v0.6: experimental contact reconciliation on existing native UPDATE samples.
 Pressure is zero when WinTab tip is released. Native DOWN/UP/CANCELED
 boundaries are preserved. DebugView reports mismatches. Only the window
 thread consumes WinTab state. This does NOT synthesize missing pointer
 messages, does not guarantee a click, and retains 0..1024 output.
 Validate InkTest tip mapping before use. Not compiled/tested on Windows.

v0.7: PenProbe.exe is a standalone synthetic pen test (Windows 10 1809+).
Run with BridgeLoader detached. Place mouse on an empty canvas within 5 seconds.
It injects DOWN, 60 pressure-varying UPDATE samples, then UP. Do not use on controls.
No automatic WinTab-to-synthetic forwarding yet. Original v0.6 bridge is unchanged.
Requires a recent Windows SDK. Source only; not compiled or tested on Windows.

v0.8: InkRelay.exe (experimental standalone WinTab to synthetic Windows Ink).
Run without BridgeLoader. Focus target, Ctrl+Alt+F8 arms/disarms; Ctrl+Alt+F9 exits.
Uses current system cursor coordinates, not raw tablet coordinates. Requires WinTab
packets to reach the hidden window while target is foreground; this is driver-dependent.
Original mouse/pen events may duplicate synthetic events. Test on blank canvas only.
Pressure remains 0..1024. Not compiled or tested on Windows.

V0.9: InkRelay without arguments lists monitor indices. Run InkRelay.exe 1 (choose actual index). Optional second argument flipY reverses vertical mapping. Uses absolute WinTab packet coordinates and context output extents; test orientation and calibration before drawing. Hooks unchanged. No Windows build/runtime validation.

V0.10 - duplicate-event mitigation (not global suppression)
Disable Windows Ink in Huion settings for relay-only testing; keep WinTab enabled. Do not run BridgeLoader concurrently with InkRelay. Relay requests a non-system WinTab context (CXO_SYSTEM cleared, sysMode false). This does not disable independent native HID events. Relay only injects over the armed foreground root window, and requires an observed tip release after arming or focus loss. Test hover then lift and touch again. If duplicate strokes remain, stop the relay. Windows build and device tests pending.

v0.11: BridgePressureSnapshot exports raw pressure, reported minimum and
maximum, and normalized float without Windows Ink quantization. Call only
on the context owner thread. InkTest counts distinct raw samples; F5 resets.
The count is observational, not a guarantee of hardware resolution.
Existing hooks and relay still use the Windows Ink 0..1024 range.
No direct Unity float hook is installed: its ABI and thread ownership need
runtime validation. Windows compilation and execution remain untested.

v0.12: Experimental IL2CPP float pressure hook using MinHook v1.3.4.
CMake fetches MinHook (Git and Internet required). RVA 0x392FE10 is
accepted only if the first 32 bytes match the supplied GameAssembly.dll.
The hook runs after successful WinTab/Unity attachment and falls back to
original pressure outside the owner thread or without a valid sample.
DebugView: float pressure enabled / float pressure unavailable.
No on-disk binary patch. Windows compilation and runtime not verified.
Contact and native pointer events still required; full brush precision
and the method identity/ABI require runtime verification.

v0.13: experimental IL2CPP contact hook at RVA 0x392FEB0, guarded by
32 bytes from the supplied GameAssembly.dll. Uses WinTab contact on the
context owner thread when valid; otherwise calls the original function.
DebugView: HuionInkBridge: stylus contact enabled / unavailable.
Detach disables contact hook before pressure hook. Does not generate missing
pointer events. Windows compilation and runtime validation still required.

V0.14: experimental GetTipDown hook at RVA 0x3930750. Disassembly
shows a byte-valued static field return; the hook supplies the current
WinTab contact level, not a one-shot edge. Original fallback on other
threads or invalid samples. Signature guard uses 32 original bytes.
DebugView: HuionInkBridge: tip state enabled / unavailable.
No synthetic pointer events are generated by this hook. If the method
expects a per-frame edge, this implementation needs adjustment.
Windows compilation and runtime remain unverified.

V0.15: experimental CalcStylusPressure override (RVA 0x3930410).
Disabled by default. Set HUION_BRIDGE_CALC=1 in the environment of VRoid Studio BEFORE launching VRoid, then attach normally. Setting it only in BridgeLoader does not affect an already running VRoid process.
The disassembly shows scalar float division, multiplication and clamping. The override bypasses original scaling and may change brush behavior. No valid WinTab sample or different thread: original function runs. Restart VRoid without the environment variable to restore default behavior. ABI inferred from disassembly; Windows runtime not tested.

v0.16: InkRelay packet-driven Hover/TipDown/Drawing/TipUp state machine.
Failed synthetic UP retains down state and disarms relay; timer retries release.
This is not a Unity frame clock and does not change the IL2CPP hook semantics.
PenStateTest exercises transitions independently of Windows.

v0.17: WinTab state and lifecycle guarded by recursive mutex; BridgeSample returns contact and pressure from a single locked sample. Hooks retain owner-thread restriction; this is not Unity frame synchronization. Hook installation/removal concurrency and driver reentrancy require Windows validation.

v0.18: timestamped history (1024 samples). Include sample_ring.h for PenSample ABI.
BridgeReadSamples(uint64_t* cursor, PenSample* out, UINT capacity, uint64_t* lost)
returns number copied; initialize each reader cursor to zero and preserve it between calls.
Lost counts overwritten or cleared samples. Invalid samples mark proximity loss/stop.
BridgeSampleFrequency() returns QPC ticks per second. History is protected by stateMutex.
Existing Unity hooks still read the latest sample; history is not yet consumed per frame.

v0.19: BridgeConsumeFrame(uint64_t* cursor, FrameSamples* frame) drains the ring under one lock. Initialize both arguments to zero, retain them between calls. See frame_samples.h. Both down and up can be true in one frame. A discontinuity indicates overwritten history; edges after a gap are not guaranteed to be physical transitions. No verified Unity frame callback is installed; existing hooks remain unchanged. This API is a C++ ABI interface.

v0.20 - Explicit Unity frame boundary (experimental)
BridgeBeginUnityFrame(uint64_t token) consumes samples on the calling thread.
BridgeUnityFrameSnapshot(FrameSamples*) returns stable state during the frame.
BridgeEndUnityFrame() restores live reads; BridgeResetUnityFrame() clears consumer state.
IL2CPP pressure/contact hooks use the latched sample on their owner thread when active.
Call Begin once per actual frame, with a unique token, before queries; End after queries.
No automatic PlayerLoop hook is installed: callback address and ABI are not verified.
Down/up flags are available in the snapshot; GetTipDown still returns held state.

v0.30 cumulative experimental update
HUION_BRIDGE_FRAME=1 (set before launching VRoid) enables lazy frame synchronization via il2cpp_resolve_icall and UnityEngine.Time::get_frameCount. The export exists in the supplied GameAssembly; the runtime resolution, ABI and thread suitability are not verified. Disabled by default. No PlayerLoop detour is installed. Snapshot persists until next observed frame; calls outside Update can see the same snapshot. Existing tip hook remains a level, not an edge. Gap recovery records release; BridgeFrameDiagnostics reports sample age in ms, sequence and gap, not end-to-end latency. Native duplicate events are not eliminated. Run build-test.ps1 on Windows. Original DLLs unchanged.

GUI edition (based on v0.30): run build-test.ps1 then build\Release\BridgeGUI.exe.
Refresh selects visible windows containing VRoid in the title. Connect/Disconnect
request the existing bootstrap; DebugView is required to verify actual hook status.
Start test displays local WinTab samples only, not remote VRoid pressure.
Stop test and disconnect before launching InkRelay. Monitor index is zero-based;
InkRelay console lists monitors. Ctrl+Alt+F8 toggles, Ctrl+Alt+F9 exits.
The GUI does not configure environment flags in an already running VRoid process.
Windows build/runtime not verified. Planned SHA-256 profiles, INI and calibration
are not implemented in this edition.

v0.50: Pressure INI beside bridge DLL, edited via GUI Notepad button. Reconnect/restart capture to reload. Minimum/Maximum are normalized fractions; Gamma <1 increases low pressure; Smoothing 0 disables filter; Deadzone is normalized after calibration; TipMask defaults to 1. Invalid configuration falls back to defaults. Raw pressure remains available; processed pressure is zero without contact. Reference SHA256 manifest is informational only, not enforced. Windows build/runtime not validated.

v0.60: GUI local diagnostics: sample count, distinct raw levels, ring loss, sample age, pressure history graph, CSV export of last 512 samples, reset statistics. Age is not end-to-end latency. verify-profile.ps1 checks reference hashes manually before connecting; metadata path assumes standard Unity layout. No automatic enforcement. Windows GUI not compiled here.

v0.70: native GUI calibration fields, active INI save, named profiles, button mask and bounded pressure-sensitive GDI drawing preview. Save active and restart local capture or reconnect to apply. Preview samples the latest position every 50 ms; it is not a full packet drawing renderer. Profile loading only edits fields until Save active. Windows build and device testing remain required.

v0.80: GUI consumes every retained WinTab sample, interpolates position and pressure (up to 64 subdivisions per segment), breaks strokes on buffer loss and invalid/contact-off samples. Timer requests 16 ms; actual scheduling varies. Coordinate range is queried from the active context. Automatic calibration, reconnect and device monitoring remain pending. Windows build not verified.

v0.90: Start local test, Auto calibration, vary pressure, Apply range, Save active. The estimator uses timer snapshots of raw pressure during contact (not every packet), requires 16 observations and at least 10% span. The live graph previews the static gamma/deadzone/range transfer, excluding temporal smoothing. Restart test or reconnect to apply. Device monitoring, automatic reconnection, custom point curves, automatic binary compatibility and remote hook telemetry remain pending. Windows build not verified.

v1.00 candidate: Bootstrap refuses unknown on-disk GameAssembly.dll and UnityPlayer.dll SHA-256 hashes using Windows CNG. This does not verify in-memory modifications or metadata; use verify-profile.ps1 for metadata. Hashing is synchronous and may delay attach. GitHub Actions Windows x64 build/test workflow included; not executed here. Release tests explicitly enable assertions. GUI and existing features retained. IPC, custom point curves, device recovery and remote telemetry remain pending.
