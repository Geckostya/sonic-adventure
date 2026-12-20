# The game's functional tests, engine/tests/game/: each includes one of the
# game's sources whole and checks what it does, its edge cases among it.
# tools/game_tests.py builds each for the host with clang, stubs what the
# link lacks, and runs each case in a process of its own. They need no disc.
# GAME_TESTS picks tests by a part of their path, and GAME_TEST_CASES runs
# only the cases whose name holds it
GAME_TEST_ARGS = $(if $(GAME_TEST_CASES),-k $(GAME_TEST_CASES)) $(if $(VERBOSE),-v) $(GAME_TESTS)

game-test:
	$(Q)python3 tools/game_tests.py $(GAME_TEST_ARGS)

# the same, built with clang's coverage: build/game-tests/coverage.txt holds
# each source's lines, branches and functions the tests reach, and every
# source of src/ no test includes, at 0
game-coverage:
	$(Q)python3 tools/game_tests.py --coverage --all-sources $(GAME_TEST_ARGS)

# how many small faults in each tested source its test catches
game-mutate:
	$(Q)python3 tools/game_mutate.py $(if $(GAME_TESTS),$(GAME_TESTS),src/)
.PHONY: game-test game-coverage game-mutate
