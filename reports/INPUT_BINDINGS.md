# Input bindings

`setMousePos` moves the desktop cursor in normalized window coordinates.
`setLightBar` logs the requested controller and RGB values until controller
light-bar support is available. Both return null. The headless PS3 probe showed
no observable device effect; the active input vtable remains unverified.

The PS3 script wrappers were retraced in Ghidra: `setMousePos` converts two
arguments to floats and dispatches through input vtable offset `0x34`;
`setLightBar` forwards the controller index and three low bytes through offset
`0x84`. Both return null. The candidate zero-return and empty targets are not
enough to establish which vtable is active, so both remain unverified.

The tested PS3 build does not register `Input.translateString`. Its native
wrapper uses the localization lookup and falls back to the input string.
OpenEgg exposes it using the same lookup as `_`. Tests compared that lookup
with retail's `_`; they did not compare a retail `Input.translateString` call.

The `dev_keyboard` INI setting selects script-facing keyboard events or
mapped controller events. Headless checks cover Right and Return press,
release and held state in both modes. With controller mapping, an editor test
placed an object, navigated Quit with arrow keys, and returned to the main
menu after choosing both No and Yes on the save prompt. The save test used an
isolated save directory. These checks do not cover every editor exit path or
physical controller hardware.

The direct-launch exit checks previously logged two process teardown
exceptions. Those no longer appear after retaining process handles during
list reset; see [process methods](PROCESS.md). The same save and discard paths now pass a normal menu-launched editor
check; see [process methods](PROCESS.md).

Controller mode suppresses raw keyboard events and the F1 and equals-key
host debug shortcuts. Mapped keys still drive controller buttons and the
first controller's axes. Headless checks cover W, Right, N, 1 and F1 in both
modes; the editor Quit flow still reaches the title screen. Text-entry dialogs
continue to accept text. Physical controller and text-entry hardware paths
were not exercised by these checks.

Keyboard controller mode now sends distinct controller codes for L2, R2 and
right-stick directions. Headless checks cover press and held state for 1, 3
and I; development keyboard mode still reports the keyboard codes. Physical
triggers and stick directions now produce controller press, held and release
events. An SDL virtual controller checked both triggers and both sticks above
and below the desktop threshold. The default threshold of 0.5 is a desktop
choice; PS3 hardware thresholds and physical controllers remain unverified.
