"""The Quick Dictionary (Plugins/Quick Dictionary.livecode) finds entries
in the docs database the IDE ships (Documentation/.../api.sqlite).

Its search fields build an SQL query whose library filter (Script,
Builder or Data Grid: one is always chosen) named OpenXTalk Lite's
libraries, 'Script' and 'Builder'. OXT-Beyond's docs builder names them
as LiveCode does ('LiveCode Script', builder/docs_builder.livecodescript),
so every search found nothing (LittleNemo, openxtalk.org p=27783). The
query each field builds is run here against a database with each naming,
the way the field's SearchDB builds it."""
import os
import re
import sqlite3
import unittest

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
SCRIPTS = os.path.join(REPO, 'stack-scripts', 'ide', 'Plugins',
                       'Quick Dictionary.livecode.bst', 'scripts')
FIELDS = {
    'Cerca': 'stack_Quick_Dictionary_field_id_16434.livecodescript',
    'Cerca2': 'stack_Quick_Dictionary_field_id_1006.livecodescript',
}
BUILDER = os.path.join(REPO, 'builder', 'docs_builder.livecodescript')
TYPES = ['command', 'function', 'property', 'keyword']
LITE = {'Script': 'Script', 'Builder': 'Builder', 'Datagrid': 'Data Grid'}
BEYOND = {'Script': 'LiveCode Script', 'Builder': 'LiveCode Builder', 'Datagrid': 'Data Grid'}


def library_clauses(script):
    """The text each library button adds to the query, by button name."""
    clauses = {}
    for m in re.finditer(r'if the hilite of btn "(\w+)" then put "([^"]*)" after tSQL', script):
        clauses[m.group(1)] = m.group(2)
    return clauses


def query(script, button, temp):
    """SearchDB's query with one library button and every type chosen."""
    m = re.search(r'put "(SELECT [^"]*)" & temp & "([^"]*)" into tSQL', script)
    sql = m.group(1) + temp + m.group(2)
    sql += library_clauses(script)[button]
    sql += 'AND entry_type IN ( ' + ','.join(" '%s'" % t for t in TYPES) + ')'
    return sql


def database(names):
    db = sqlite3.connect(':memory:')
    db.execute('CREATE TABLE dictionary_data(api_id integer, library_name text, '
               'entry_name text, entry_type text, entry_data text)')
    for button, name in names.items():
        db.execute('INSERT INTO dictionary_data VALUES (1, ?, ?, ?, ?)',
                   (name, 'answer ' + button.lower(), 'command', ''))
    return db


class QuickDictionaryLibraries(unittest.TestCase):
    def scripts(self):
        for name, file in FIELDS.items():
            with open(os.path.join(SCRIPTS, file), encoding='utf-8') as f:
                yield name, f.read()

    def test_the_builder_names_the_libraries_as_livecode(self):
        with open(BUILDER, encoding='utf-8') as f:
            text = f.read()
        self.assertIn('docsBuilderParseDictionary("LiveCode Script"', text)

    def test_each_field_has_the_three_filters(self):
        for name, script in self.scripts():
            with self.subTest(field=name):
                self.assertEqual(sorted(library_clauses(script)), ['Builder', 'Datagrid', 'Script'])

    def test_each_filter_finds_entries_in_oxt_beyonds_database(self):
        db = database(BEYOND)
        for name, script in self.scripts():
            for button in BEYOND:
                with self.subTest(field=name, filter=button):
                    rows = db.execute(query(script, button, 'answer')).fetchall()
                    self.assertEqual(rows, [('answer ' + button.lower(), 'command')])

    def test_each_filter_still_finds_entries_in_a_lite_database(self):
        db = database(LITE)
        for name, script in self.scripts():
            for button in LITE:
                with self.subTest(field=name, filter=button):
                    rows = db.execute(query(script, button, 'answer')).fetchall()
                    self.assertEqual(rows, [('answer ' + button.lower(), 'command')])

    def test_a_filter_finds_only_its_own_library(self):
        db = database(BEYOND)
        for name, script in self.scripts():
            with self.subTest(field=name):
                rows = db.execute(query(script, 'Script', 'answer')).fetchall()
                self.assertEqual(rows, [('answer script', 'command')])


if __name__ == '__main__':
    unittest.main()
