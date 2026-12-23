#!/usr/bin/env perl

# Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
# (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
# Seth Morrow (2026); its Git history and CHANGELOG.md say what changed.

use File::Basename;

$test_wrapper = $ARGV[0];
$test_exec = $ARGV[1];
$test_dir = dirname($test_exec);
$test_log = $ARGV[2];

# Use an interpreter, if specified.
if ($test_wrapper eq "" && $ENV{"INTERPRETER"} ne "") {
	$test_wrapper = $ENV{"INTERPRETER"};
}

$test_command_line = "$test_wrapper $test_exec --tap=$test_log";

chdir $test_dir or die "Failed to change directory!";
print "$test_command_line\n";

# On Windows, Perl's exec starts the program and ends this one at once, with
# success: the build would go on before the tests have run, and a test that
# fails would not fail it. There the tests are waited for, and their exit
# status is this script's.
if ($^O eq "MSWin32") {
	$status = system "$test_command_line";
	die "Failed to run tests!" if $status == -1;
	# (What system gives has only the low byte of the exit status, which is 0
	# for one of 256: whether it was 0 is asked of the whole)
	exit(0) if ${^CHILD_ERROR_NATIVE} == 0;
	exit((($status >> 8) & 0xff) || 1);
}

exec "$test_command_line" or die "Failed to run tests!";
