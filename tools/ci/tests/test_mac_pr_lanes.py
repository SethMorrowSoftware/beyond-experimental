# Copyright (C) 2026 OXT-Beyond contributors.
#
# This file is part of OXT-Beyond.
#
# OXT-Beyond is free software; you can redistribute it and/or modify it under
# the terms of the GNU General Public License v3 as published by the Free
# Software Foundation.
#
# OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
# WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
# FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
# details.
#
# You should have received a copy of the GNU General Public License
# along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.

"""Which Mac jobs a pull request runs, and the switch that restores them.

GitHub runs at most five Mac jobs at once for the whole account, standard
and larger runners together, and on 1 December 2026 28 Mac jobs of the
three OXT repositories waited behind five. So since that day a pull
request builds both Macs (the universal app needs both) but tests only
the arm64 one and skips the macOS 26 tour; pushes to main, tags,
dispatches and the release build run everything, as before. The
repository variable MAC_FULL_PR_CHECKS set to 'on' gives pull requests
the full set again (BUILDING.md, "Continuous integration").

"Test mac-universal (x86_64)" is a required check of main, so on a
pull request a Linux stand-in job answers it under that name, and only
there: otherwise it is skipped under another name, so it can never
answer for a real Intel test that failed.

This test evaluates the workflow's expressions the way Actions does, for
every kind of run, both with and without the switch.

  python3 -m unittest discover -s tools/ci/tests
"""

import json
import os
import re
import unittest

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
WORKFLOW = os.path.join(REPO, '.github', 'workflows', 'build-macos.yml')
REQUIRED = 'Test mac-universal (x86_64)'
EVENTS = ('pull_request', 'push', 'workflow_dispatch', 'workflow_call')


def load():
    import yaml
    with open(WORKFLOW, encoding='utf-8') as f:
        return yaml.safe_load(f)


def evaluate(expression, ctx):
    """Evaluate the expressions of these jobs as Actions would: && and ||
    return an operand, ! negates, == and != compare, a missing property
    is null, fromJSON parses its argument. Anything else is a failure."""
    body = expression.strip()
    if not (body.startswith('${{') and body.endswith('}}')):
        return body
    body = body[3:-2].strip()
    tokens = re.findall(r"fromJSON\('((?:[^']|'')*)'\)|'((?:[^']|'')*)'|(&&|\|\||==|!=|!|\(|\))"
                        r"|([A-Za-z_][\w.-]*)|(\S)", body)
    out = []
    values = []
    for fj, s, op, name, bad in tokens:
        if bad:
            raise ValueError('unexpected %r in %s' % (bad, expression))
        if fj:
            values.append(json.loads(fj.replace("''", "'")))
            out.append('_v[%d]' % (len(values) - 1))
        elif s or (not op and not name):
            values.append(s.replace("''", "'"))
            out.append('_v[%d]' % (len(values) - 1))
        elif op:
            out.append({'&&': ' and ', '||': ' or ', '!': ' not '}.get(op, ' %s ' % op))
        elif name == 'fromJSON':
            out.append('_fj')
        else:
            value = ctx
            for part in name.split('.'):
                value = value.get(part) if isinstance(value, dict) else None
            values.append(value)
            out.append('_v[%d]' % (len(values) - 1))
    return eval(''.join(out), {'__builtins__': {}}, {'_v': values, '_fj': json.loads})


def context(event, switch, build='true'):
    return {
        'github': {'event_name': event},
        'vars': {'MAC_FULL_PR_CHECKS': switch} if switch is not None else {},
        'needs': {'gate': {'outputs': {'build': build}}},
    }


class MacPullRequestLanes(unittest.TestCase):

    def setUp(self):
        self.jobs = load()['jobs']

    def arches_tested(self, ctx):
        matrix = evaluate(self.jobs['test']['strategy']['matrix'], ctx)
        return [(row['arch'], row['runner']) for row in matrix['include']]

    def lean(self, event, switch):
        return event == 'pull_request' and switch != 'on'

    def test_the_evaluator_sees_the_difference(self):
        # a blind evaluator could pass everything below
        expr = "${{ !(github.event_name == 'pull_request' && vars.MAC_FULL_PR_CHECKS != 'on') }}"
        self.assertFalse(evaluate(expr, context('pull_request', None)))
        self.assertTrue(evaluate(expr, context('pull_request', 'on')))
        self.assertTrue(evaluate(expr, context('push', None)))

    def test_which_macs_test(self):
        full = [('arm64', 'macos-15'), ('x86_64', 'macos-15-intel')]
        for event in EVENTS:
            for switch in (None, 'on', 'off', ''):
                with self.subTest(event=event, switch=switch):
                    got = self.arches_tested(context(event, switch))
                    want = full[:1] if self.lean(event, switch) else full
                    self.assertEqual(got, want)

    def test_the_build_still_makes_both_slices(self):
        # the universal app needs both, on every event
        rows = self.jobs['build']['strategy']['matrix']['include']
        self.assertEqual([r['arch'] for r in rows], ['arm64', 'x86_64'])

    def test_the_macos_26_tour_only_off_a_lean_pull_request(self):
        cond = self.jobs['tour-macos-26']['if']
        for event in EVENTS:
            for switch in (None, 'on'):
                with self.subTest(event=event, switch=switch):
                    self.assertEqual(bool(evaluate(cond, context(event, switch))),
                                     not self.lean(event, switch))
                    # and a draft still runs nothing
                    self.assertFalse(evaluate(cond, context(event, switch, build='false')))

    def test_the_stand_in_answers_the_required_check_only_when_the_intel_test_is_left_out(self):
        job = self.jobs['test-intel-stand-in']
        self.assertEqual(job['runs-on'], 'ubuntu-24.04')
        self.assertEqual(job['needs'], 'gate')
        # the real check's name, as the matrix job makes it
        self.assertEqual(self.jobs['test']['name'].replace('${{ matrix.arch }}', 'x86_64'), REQUIRED)
        for event in EVENTS:
            for switch in (None, 'on', 'off'):
                with self.subTest(event=event, switch=switch):
                    ctx = context(event, switch)
                    runs = bool(evaluate(job['if'], ctx))
                    name = evaluate(job['name'], ctx)
                    intel_tested = ('x86_64', 'macos-15-intel') in self.arches_tested(ctx)
                    self.assertEqual(runs, not intel_tested)
                    self.assertEqual(name == REQUIRED, runs)
                    self.assertFalse(evaluate(job['if'], context(event, switch, build='false')))

    def test_the_stand_in_does_nothing_but_say_so(self):
        steps = self.jobs['test-intel-stand-in']['steps']
        self.assertEqual(len(steps), 1)
        self.assertNotIn('uses', steps[0])
        self.assertTrue(steps[0]['run'].strip().startswith('echo "::notice::'))


if __name__ == '__main__':
    unittest.main()
