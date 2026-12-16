# Testing your game
A game is easier to change when something checks, in seconds, that it still does what it did. NVGT can run tests written in NVGT itself: each test is a function, and `nvgt --test` finds and runs them.

## Writing tests
A test file is an ordinary .nvgt file with no `main()` function. It includes whatever part of the game it tests, and holds test functions: functions that return `void`, take no arguments and whose names start with `test_`. A test passes if it returns, and fails if it throws an exception, which is what a failed `assert()` does.

```
#include "../src/inventory.nvgt"

void test_new_inventory_is_empty() {
	inventory inv;
	assert(inv.count() == 0);
}

void test_adding_an_item() {
	inventory inv;
	inv.add("key");
	assert(inv.has("key"), "the key wasn't added");
}
```

A test may declare two globals named after it:
* `const int test_name_level = 1;` gives it a level from 1 to 3, 2 when it declares none: 1 for quick tests, 2 for the usual ones and 3 for slow or rarely needed ones. Tests above level 2 only run when asked for, with `-l3` or by name with `-t`.
* `bool test_name_skip = ...;` skips the test while it is true, for example `bool test_audio_skip = !system_is_headless;`.

Helpers that several test files include are best kept in a subfolder, since every .nvgt file directly inside a test folder is run as a test file.

## Running tests
`nvgt --test tests` runs every test file in the tests folder, and any number of files and folders can be given. Options for the runner come after `--`, for example `nvgt --test tests -- -v -tadding_an_item`:
* -v: print every test, and what each file printed even when it passed.
* -tname: only run the named test (`test_name` or just `name`), whatever its level. Can be repeated.
* -dname: don't run the named test. Can be repeated.
* -lN: run tests up to level N, from 1 to 3 (2 by default).
* -jN: run up to N files at once (the number of processors by default).
* -sN: give up on a file after N seconds (300 by default).

The runner prints each failure with the file, the test, the exception and where it happened, followed by what that file printed, then a summary. It exits with 0 when every test passed and 1 otherwise, so a build server can use it as is.

Paths are relative to the folder `nvgt --test` was started from, and every test file runs in that folder too.

## How tests run
Each test file runs in its own process, which keeps files apart: each can include different parts of the game, or helpers with the same names as another file's, and a crash or a hang ends only that file. Files run several at once.

Every process is headless, as with `NVGT_HEADLESS=1` (see Toolkit Configuration): no window is shown and no dialog opens, sounds play to no device and the user's screen reader stays quiet, while the game works as it otherwise would. A test can send keys with `simulate_key_down` and `simulate_key_up`, and the window receives them.

A test that waits for time to pass, a cooldown or a timer for example, can turn on `virtual_time`: `wait()` then advances the clock instead of sleeping, so a minute of game time takes a fraction of a second while timers and sounds follow it. The runner turns it off after each test.

A single file can also be run without the runner, with the runner's test harness added to it: `nvgt -i <NVGT folder>/include/testing/case.nvgt my_tests.nvgt`.
