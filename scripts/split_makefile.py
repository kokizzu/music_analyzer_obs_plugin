#!/usr/bin/env python3
"""Plan, apply, verify and publish an order-preserving Makefile split."""
import argparse
import ast
import difflib
import hashlib
import json
from pathlib import Path
import re
import subprocess
import tempfile
import importlib.util

ROOT = Path(__file__).resolve().parents[1]
STATE = ROOT / 'build/makefile_split/plan.json'
MAINTENANCE = '''\n.PHONY: plan-makefile-split apply-makefile-split verify-makefile-split stage-makefile-split unstage-makefile-split publish-makefile-split test-makefile-source
plan-makefile-split: scripts/split_makefile.py
\t$(PYTHON) scripts/split_makefile.py plan
apply-makefile-split: scripts/split_makefile.py
\t$(PYTHON) scripts/split_makefile.py apply
verify-makefile-split: scripts/split_makefile.py
\t$(PYTHON) scripts/split_makefile.py verify
stage-makefile-split: scripts/split_makefile.py
\t$(PYTHON) scripts/split_makefile.py stage
unstage-makefile-split: scripts/split_makefile.py
\t$(PYTHON) scripts/split_makefile.py unstage
publish-makefile-split: scripts/split_makefile.py
\t$(PYTHON) scripts/split_makefile.py publish
test-makefile-source: tests/test_makefile_source.py scripts/makefile_source.py
\t$(PYTHON) tests/test_makefile_source.py
'''


def git(*args, data=None):
    result = subprocess.run(['git', *args], cwd=ROOT, input=data, text=True, capture_output=True)
    if result.returncode:
        raise RuntimeError(result.stdout + result.stderr)
    return result.stdout


def staged_selection(head, primary):
    """Return the exact changed primary paths plus tracked modules being removed."""
    tracked = set(git('ls-tree', '-r', '--name-only', head).splitlines())
    changed = set()
    for path, content in primary.items():
        if path not in tracked:
            changed.add(path)
            continue
        baseline = git('show', head + ':' + path)
        if path.endswith('.py'):
            baseline = clean_adapter_whitespace(baseline)
        if baseline != content:
            changed.add(path)
    tracked_modules = set(git('ls-tree', '-r', '--name-only', head, '--', 'make/sections').splitlines())
    expected_deleted = tracked_modules - {p for p in primary if p.startswith('make/sections/')}
    return changed | expected_deleted, expected_deleted


def sha(text):
    return hashlib.sha256(text.encode()).hexdigest()


def normalize_source(text):
    """Keep one final newline and discard trailing blank Makefile lines."""
    return text.rstrip('\n') + '\n' if text else ''


def shebang_first(text):
    lines = text.splitlines(True)
    for i, line in enumerate(lines):
        if line.startswith('#!'):
            return line + ''.join(lines[:i] + lines[i + 1:])
    return text


def clean_adapter_whitespace(text):
    return ''.join(line.rstrip(' \t\n') + ('\n' if line.endswith('\n') else '') if 'read_makefile(' in line else line for line in text.splitlines(True))


def workflow_for(text):
    """Name a Makefile module for its dominant target workflow."""
    categories = {
        'android': ('android', 'auphy', 'ble'),
        'windows': ('windows', 'msvc', 'mingw', 'wine', 'win32', 'win64', 'signing', 'certificate'),
        'standalone': ('standalone', 'runtime', 'ini', 'release', 'packaging'),
        'basic-pitch': ('basic_pitch', 'basic-pitch', 'onnx'),
        'tempo': ('bpm', 'tempo', 'beat', 'ballroom', 'candombe', 'filobass', 'gtzan'),
        'drums': ('drum', 'hihat', 'hi-hat', 'kick', 'snare', 'crash', 'cymbal'),
        'guitar': ('guitar', 'fret', 'zealot', 'fretboard', 'gaps'),
        'vocals': ('vocal', 'voice', 'demucs', 'separator', 'mir1k', 'vocadito'),
        'chords': ('chord', 'piano', 'keyboard', 'maestro', 'maps', 'bach10', 'midi'),
        'corpora': ('musicnet', 'egmd', 'nsynth', 'dataset', 'multitrack', 'iowa', 'philharmonia', 'slakh', 'urmp', 'synthsod', 'medleydb'),
        'maintenance': ('makefile', 'repo-text', 'git-status', 'worktree', 'target', 'commit', 'push', 'remote', 'ssh'),
        'analyzer': ('analyzer', 'instrument', 'detection', 'accuracy', 'real-note', 'routing'),
    }
    operation_words = {
        'all', 'analyze', 'audit', 'benchmark', 'build', 'capture', 'check', 'clean',
        'compare', 'debug', 'deploy', 'download', 'evaluate', 'extract', 'find',
        'generate', 'inspect', 'install', 'list', 'measure', 'plan', 'prepare',
        'refresh', 'report', 'run', 'search', 'show', 'summarize', 'test', 'trim',
        'update', 'verify', 'write',
    }
    scores = {category: 0 for category in categories}
    targets = []
    for line in text.splitlines():
        if line.startswith('.PHONY:'):
            targets.extend(re.findall(r'[A-Za-z0-9_.%/-]+', line.partition(':')[2]))
            continue
        match = re.match(r'^([^\s#:=]+)\s*:', line)
        if match:
            targets.append(match.group(1))
    for target in targets:
        name = target.lower()
        if name.startswith('$('):
            continue
        words = name.split('-')
        if words and words[0] in operation_words:
            words = words[1:]
        searchable = '-'.join(words)
        for category, needles in categories.items():
            if any(needle in searchable for needle in needles):
                scores[category] += 1
    if not targets:
        for category, needles in categories.items():
            scores[category] = sum(text.lower().count(needle) for needle in needles)
    category, score = max(scores.items(), key=lambda item: item[1])
    return category if score else 'core'


def split(text):
    lines = text.splitlines(True)
    chunks, start, depth, chunk_bytes = [], 0, 0, 0
    continuation = False
    for i, line in enumerate(lines):
        word = line.strip().split(' ', 1)[0]
        # A new top-level statement is a safe include boundary once any
        # previous recipe/continuation has ended. This also lets long runs of
        # Make variable assignments split at 10 KiB instead of waiting for a
        # blank line that may never occur.
        if (not depth and not continuation and i > start and not line.startswith('\t') and
                (chunk_bytes >= 9000 or chunk_bytes + len(line.encode()) > 15 * 1024)):
            chunks.append(''.join(lines[start:i]))
            start = i
            chunk_bytes = 0
        chunk_bytes += len(line.encode())
        if not line.startswith('\t') and not continuation:
            if word in ('define', 'ifdef', 'ifndef', 'ifeq', 'ifneq'):
                depth += 1
            elif word in ('endef', 'endif'):
                depth -= 1
        continuation = line.rstrip('\n').endswith('\\')
    assert depth == 0 and not continuation
    chunks.append(''.join(lines[start:]))
    assert ''.join(chunks) == text
    chunks = [chunk.rstrip('\n') + '\n' for chunk in chunks]
    modules = {}
    counts = {}
    for chunk in chunks:
        category = workflow_for(chunk)
        counts[category] = counts.get(category, 0) + 1
        modules[f'make/sections/{category}-{counts[category]:03}.mk'] = chunk
    loader = '# Workflow Makefile modules; include order preserves source semantics.\n# See make/README.md. Use scripts/makefile_source.py for source inspection.\n'
    loader += ''.join('include ' + name + '\n' for name in modules)
    return {'Makefile': loader, **modules}


def adapt(text, test=False):
    """Adapt only statically identified Makefile reads, leaving other I/O alone."""
    if 'Makefile' not in text:
        return text
    tree = ast.parse(text)
    aliases = set()
    def is_make(node):
        return any(isinstance(n, ast.Constant) and n.value == 'Makefile' for n in ast.walk(node)) or isinstance(node, ast.Name) and node.id in aliases
    for node in ast.walk(tree):
        if isinstance(node, ast.Assign) and is_make(node.value):
            aliases.update(target.id for target in node.targets if isinstance(target, ast.Name))
    lines = text.splitlines(True)
    offsets = [0]
    for line in lines:
        offsets.append(offsets[-1] + len(line.encode()))
    raw = text.encode()
    edits = []
    for node in ast.walk(tree):
        if isinstance(node, ast.Call) and isinstance(node.func, ast.Attribute) and node.func.attr == 'read_text':
            value = ast.get_source_segment(text, node.func.value)
            original = ast.get_source_segment(text, node)
            arguments = original[original.index('.read_text(') + len('.read_text('):-1]
            replacement = 'read_makefile(' + value + (', ' + arguments if arguments else '') + ')'
            edits.append((offsets[node.lineno - 1] + node.col_offset, offsets[node.end_lineno - 1] + node.end_col_offset, replacement.encode()))
    if not edits:
        return text
    for begin, end, replacement in sorted(edits, reverse=True):
        raw = raw[:begin] + replacement + raw[end:]
    result = raw.decode()
    tree = ast.parse(result)
    position = 0
    for node in tree.body:
        if isinstance(node, ast.Expr) and isinstance(node.value, ast.Constant) and isinstance(node.value.value, str) or isinstance(node, ast.ImportFrom) and node.module == '__future__':
            position = node.end_lineno
        else:
            break
    lines = result.splitlines(True)
    bootstrap = ''
    if test:
        bootstrap = "import sys as _makefile_sys\nfrom pathlib import Path as _MakefilePath\n_makefile_sys.path.insert(0, str(_MakefilePath(__file__).resolve().parents[1] / 'scripts'))\n"
    lines.insert(position, bootstrap + 'from makefile_source import read_makefile\n')
    result = ''.join(lines)
    ast.parse(result)
    return clean_adapter_whitespace(shebang_first(result))


def database(makefile, wrapper):
    wrapper.write_text('include ' + str(makefile) + '\n.PHONY: __verify_ordered_makefile_split\n__verify_ordered_makefile_split:\n')
    result = subprocess.run(['make', '--no-print-directory', '-p', '-f', str(wrapper), '__verify_ordered_makefile_split'], cwd=ROOT, capture_output=True, text=True, check=True)
    # Source locations and MAKEFILE_LIST necessarily change; rule and variable
    # values, including the default goal and recipes, must remain identical.
    included = re.search(r'^MAKEFILE_LIST := (.*)$', result.stdout, re.M).group(1).split()
    text = '\n'.join(line for line in result.stdout.splitlines() if not line.startswith('#') and not line.startswith('MAKEFILE_LIST :='))
    # GNU Make's hash table enumerates targets in a different order when the
    # new include-file entries are inserted. Compare complete rule/variable
    # blocks, preserving prerequisite and recipe order within each block.
    blocks = [block.strip('\n') for block in text.split('\n\n') if block.strip()]
    blocks = [block for block in blocks if block not in {name + ':' for name in [*included, 'Makefile', 'GNUmakefile']}]
    return '\n\n'.join(sorted(blocks))


def current_flattened_makefile():
    """Rebuild the current ordered Makefile from its included rule sections."""
    source = (ROOT / 'Makefile').read_text()
    include = re.compile(r'^include (make/sections/[A-Za-z0-9_.-]+\.mk)\s*$', re.M)
    sections = []

    def expand(match):
        name = match.group(1)
        if name in sections:
            raise RuntimeError('duplicate Makefile section: ' + name)
        sections.append(name)
        text = (ROOT / name).read_text()
        return text if text.endswith('\n') else text + '\n'

    flattened = include.sub(expand, source)
    if not sections:
        raise RuntimeError('no ordered Makefile modules were found')
    return normalize_source(flattened)


def git_flattened_makefile(revision):
    """Read a revision's ordered modules without using modified worktree files."""
    source = git('show', revision + ':Makefile')
    if '# Ordered Makefile sections' not in source and '# Workflow Makefile modules' not in source:
        return source
    include = re.compile(r'^include (make/sections/[A-Za-z0-9_.-]+\.mk)\s*$', re.M)

    def expand(match):
        return git('show', revision + ':' + match.group(1))

    flattened = include.sub(expand, source)
    flattened = re.sub(
        r'^ACTIVE_GOAL_FILE \?= /home/[^/\n]+/\.codex/attachments/\S+\s*$',
        'ACTIVE_GOAL_FILE ?= $(HOME)/.codex/active_goal.txt',
        flattened,
        flags=re.M,
    )
    return normalize_source(flattened)


def validate_workflow_modules(root, max_bytes=15 * 1024):
    source = (root / 'Makefile').read_text()
    paths = re.findall(r'^include (make/sections/[A-Za-z0-9_.-]+\.mk)\s*$', source, re.M)
    if len(paths) < 2:
        raise RuntimeError('Makefile needs multiple workflow modules')
    for name in paths:
        module = (root / name).read_text()
        size = len(module.encode())
        if size > max_bytes:
            raise RuntimeError(f'Makefile module exceeds {max_bytes} bytes: {name} ({size})')
        expected = workflow_for(module)
        actual = Path(name).stem.rsplit('-', 1)[0]
        if actual != expected:
            raise RuntimeError(f'Makefile module workflow mismatch: {name} should be {expected}')


def verify_current():
    """Verify current include semantics without relying on a local plan cache."""
    with tempfile.TemporaryDirectory(prefix='makefile-current-verify-') as temporary:
        folder = Path(temporary)
        flattened = folder / 'flattened.mk'
        flattened.write_text(current_flattened_makefile())
        validate_workflow_modules(ROOT)
        before = database(flattened, folder / 'before-wrapper.mk')
        after = database(ROOT / 'Makefile', folder / 'after-wrapper.mk')
        if before != after:
            raise RuntimeError('current Makefile database differs from flattened sections')

        flattened_gnu = folder / 'flattened-gnu.mk'
        gnu_text = (ROOT / 'GNUmakefile').read_text()
        include_line = 'include Makefile'
        if include_line not in gnu_text:
            raise RuntimeError('GNUmakefile no longer includes the root Makefile')
        flattened_gnu.write_text(gnu_text.replace(include_line, 'include ' + str(flattened), 1))
        gnu_before = database(flattened_gnu, folder / 'gnu-before-wrapper.mk')
        gnu_after = database(ROOT / 'GNUmakefile', folder / 'gnu-after-wrapper.mk')
        if gnu_before != gnu_after:
            raise RuntimeError('GNUmakefile database differs from flattened sections')

        test = ROOT / 'tests/test_measure_analyzer_patterns_makefile.py'
        if test.exists():
            spec = importlib.util.spec_from_file_location('split_existing_contract', test)
            module = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(module)
            outcomes = []
            for source in (flattened, ROOT / 'Makefile'):
                module.MAKEFILE = source
                try:
                    module.main()
                    outcomes.append('passed')
                except AssertionError as error:
                    outcomes.append(str(error))
            if outcomes[0] != outcomes[1]:
                raise RuntimeError('existing recipe contract differs: ' + repr(outcomes))
            print('Existing recipe contract (flattened/current):', outcomes[0])
    print('Verified current ordered sections and identical GNU Make rule/variable databases')


def verify(state):
    for p, text in state['working'].items():
        if p.startswith('scripts/stage_'):
            assert (ROOT / p).read_text() == state['before'][p]
            continue
        text = clean_adapter_whitespace(shebang_first(text)) if p.endswith('.py') else text
        if p == 'scripts/list_make_targets.py':
            text = text.replace('    parser.add_argument("--pattern", default=".")\n', '    parser.add_argument("--pattern", default=".")\n    parser.add_argument("legacy_file", nargs="?")\n    parser.add_argument("legacy_pattern", nargs="?")\n')
            text = text.replace('re.compile(args.pattern, re.IGNORECASE)', 're.compile(args.legacy_pattern if args.legacy_pattern is not None else args.pattern, re.IGNORECASE)')
            text = text.replace('Path(args.file)', 'Path(args.legacy_file or args.file)')
        assert (ROOT / p).read_text() == text, p
    joined = ''.join((ROOT / p).read_text() for p in state['working'] if p.startswith('make/sections/'))
    assert joined == state['original'], 'Section content/order changed'
    validate_workflow_modules(ROOT)
    with tempfile.TemporaryDirectory(prefix='makefile-verify-') as temporary:
        folder = Path(temporary)
        original = folder / 'original.mk'
        original.write_text(state['original'])
        before = database(original, folder / 'before.mk')
        after = database(ROOT / 'Makefile', folder / 'after.mk')
        # Wall-clock/database statistics are printed as comments and excluded.
        if before != after:
            (STATE.parent / 'database.diff').write_text(''.join(difflib.unified_diff(before.splitlines(True), after.splitlines(True))))
            raise RuntimeError('Make database differs: build/makefile_split/database.diff')
        gnu = folder / 'original-gnu.mk'
        gnu.write_text((ROOT / 'GNUmakefile').read_text().replace('include Makefile', 'include ' + str(original), 1))
        gnu_before, gnu_after = database(gnu, folder / 'gnu-before.mk'), database(ROOT / 'GNUmakefile', folder / 'gnu-after.mk')
        if gnu_before != gnu_after:
            (STATE.parent / 'gnu-database.diff').write_text(''.join(difflib.unified_diff(gnu_before.splitlines(True), gnu_after.splitlines(True))))
            raise RuntimeError('GNUmakefile database differs: build/makefile_split/gnu-database.diff')
        primary_before = folder / 'primary-before.mk'
        primary_text = normalize_source(git_flattened_makefile(state['head']) + MAINTENANCE)
        primary_before.write_text(primary_text)
        primary_sections = {p: text for p, text in state['primary'].items() if p.startswith('make/sections/')}
        for p, text in primary_sections.items():
            destination = folder / p
            destination.parent.mkdir(parents=True, exist_ok=True)
            destination.write_text(text)
        primary_after = folder / 'primary-after.mk'
        primary_after.write_text(state['primary']['Makefile'].replace('include make/sections/', 'include ' + str(folder / 'make/sections') + '/'))
        assert database(primary_before, folder / 'primary-wrapper-before.mk') == database(primary_after, folder / 'primary-wrapper-after.mk'), 'Primary Makefile database differs'
        test = ROOT / 'tests/test_measure_analyzer_patterns_makefile.py'
        if test.exists():
            spec = importlib.util.spec_from_file_location('split_existing_contract', test)
            module = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(module)
            outcomes = []
            for source in (original, ROOT / 'Makefile'):
                module.MAKEFILE = source
                try:
                    module.main()
                    outcomes.append('passed')
                except AssertionError as error:
                    outcomes.append(str(error))
            assert outcomes[0] == outcomes[1], 'Existing recipe contract changed'
            print('Existing recipe contract (before/after):', outcomes[0])
    for path in state['working']:
        if path.endswith('.py'):
            ast.parse((ROOT / path).read_text())
    print('Verified ordered workflow modules and identical GNU Make rule/variable database')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('mode', choices=['plan', 'apply', 'verify', 'stage', 'unstage', 'publish'])
    args = parser.parse_args()
    if args.mode == 'verify':
        verify_current()
        return
    if args.mode == 'plan':
        assert not git('diff', '--cached', '--name-only').strip(), 'Preserve staged work'
        root_source = (ROOT / 'Makefile').read_text()
        original = normalize_source(current_flattened_makefile() if '# Workflow Makefile modules' in root_source or '# Ordered Makefile sections' in root_source else root_source)
        working = split(original)
        original = ''.join(text for path, text in working.items() if path.startswith('make/sections/'))
        head = git('rev-parse', 'HEAD').strip()
        primary = split(normalize_source(git_flattened_makefile(head) + MAINTENANCE))
        for path in [*(ROOT / 'scripts').glob('*.py'), *(ROOT / 'tests').glob('*.py')]:
            if path.name in ('split_makefile.py', 'makefile_source.py', 'deduplicate_make_targets.py') or path.name.startswith(('manage_', 'publish_', 'stage_')):
                continue
            text = path.read_text()
            try:
                updated = adapt(text, path.parent.name == 'tests')
            except (SyntaxError, UnicodeError):
                continue
            if updated != text:
                working[str(path.relative_to(ROOT))] = updated
                name = str(path.relative_to(ROOT))
                if git('ls-files', '--', name).strip():
                    baseline = git('show', 'HEAD:' + name)
                    converted = adapt(baseline, path.parent.name == 'tests')
                    if converted != baseline:
                        primary[name] = converted
        for name in ('scripts/split_makefile.py', 'scripts/makefile_source.py', 'make/README.md', 'tests/test_makefile_source.py'):
            primary[name] = (ROOT / name).read_text()
        old_modules = sorted(str(path.relative_to(ROOT)) for path in (ROOT / 'make/sections').rglob('*.mk'))
        removed = [path for path in old_modules if path not in working]
        before = {p: (ROOT / p).read_text() if (ROOT / p).exists() else None for p in working}
        before.update({p: (ROOT / p).read_text() for p in removed})
        state = dict(head=head, original=original, working=working, primary=primary,
                     before=before, remove=removed)
        STATE.parent.mkdir(parents=True, exist_ok=True)
        STATE.write_text(json.dumps(state, indent=2) + '\n')
        print(json.dumps(dict(sections=len([p for p in working if p.endswith('.mk')]), consumers=len(working)-len(split(original)),
                             files=list(working), backup=str(STATE.relative_to(ROOT))), indent=2))
        return
    state = json.loads(STATE.read_text())
    if args.mode == 'unstage':
        assert git('rev-parse', 'HEAD').strip() == state['head'], 'Primary branch moved after split planning'
        primary = dict(state['primary'])
        primary['scripts/list_make_targets.py'] = (ROOT / 'scripts/list_make_targets.py').read_text()
        primary = {p: clean_adapter_whitespace(shebang_first(t)) if p.endswith('.py') else t for p, t in primary.items()}
        expected, expected_deleted = staged_selection(state['head'], primary)
        deleted = set(git('diff', '--cached', '--diff-filter=D', '--name-only').splitlines())
        assert deleted == expected_deleted, 'Staged Makefile deletion set differs from the reviewed plan'
        staged = set(git('diff', '--cached', '--name-only').splitlines())
        assert staged == expected, 'Staged paths differ from the reviewed Makefile split'
        for path, content in primary.items():
            assert git('show', ':' + path) == content, 'Staged content differs from plan: ' + path
        git('reset', '--quiet', '--', *sorted(expected))
        print('Unstaged only the reviewed Makefile split paths; worktree files remain intact')
        return
    if args.mode == 'apply':
        assert all(
            ((ROOT / p).read_text() if (ROOT / p).exists() else None) == before or
            ((ROOT / p).read_text() if (ROOT / p).exists() else None) == state['working'].get(p)
            for p, before in state['before'].items()
        ), 'A planned Makefile path changed after preview'
        for p, text in state['working'].items():
            if p == 'Makefile':
                continue
            destination = ROOT / p
            destination.parent.mkdir(parents=True, exist_ok=True)
            temporary = destination.with_suffix(destination.suffix + '.split-tmp')
            temporary.write_text(text)
            temporary.replace(destination)
        destination = ROOT / 'Makefile'
        temporary = destination.with_suffix('.mk.split-tmp')
        temporary.write_text(state['working']['Makefile'])
        temporary.replace(destination)
        verify(state)
        for p in state.get('remove', []):
            destination = ROOT / p
            if destination.exists():
                assert destination.read_text() == state['before'][p], 'Refusing to remove changed module: ' + p
                destination.unlink()
        return
    verify(state)
    state['primary']['scripts/split_makefile.py'] = Path(__file__).read_text()
    state['primary']['scripts/list_make_targets.py'] = (ROOT / 'scripts/list_make_targets.py').read_text()
    state['primary'] = {p: text for p, text in state['primary'].items() if not p.startswith('scripts/stage_')}
    state['primary'] = {p: clean_adapter_whitespace(shebang_first(text)) if p.endswith('.py') else text for p, text in state['primary'].items()}
    from publish_next_detection import identity
    branch, remote, primary, tip = identity()
    assert git('rev-parse', 'HEAD').strip() == state['head'] == tip
    staged = set(git('diff', '--cached', '--name-only').splitlines())
    deleted = set(git('diff', '--cached', '--diff-filter=D', '--name-only').splitlines())
    expected_staged, expected_deleted = staged_selection(state['head'], state['primary'])
    if staged:
        assert staged == expected_staged and deleted == expected_deleted, (
            'Preserve unrelated staged work; unexpected=' + repr(sorted(staged - expected_staged)) +
            '; missing=' + repr(sorted(expected_staged - staged)) +
            '; unexpected_deletions=' + repr(sorted(deleted - expected_deleted)) +
            '; missing_deletions=' + repr(sorted(expected_deleted - deleted))
        )
        for p, text in state['primary'].items():
            if p != 'scripts/split_makefile.py':
                staged_text = git('show', ':' + p)
                assert (clean_adapter_whitespace(staged_text) if p.endswith('.py') else staged_text) == text, 'Unexpected staged content: ' + p
    for p, text in state['primary'].items():
        blob = git('hash-object', '-w', '--stdin', data=text).strip()
        existing = git('ls-files', '--stage', '--', p).split()
        mode = existing[0] if existing else '100644'
        if existing and p in state['working']:
            (ROOT / p).chmod(0o755 if mode == '100755' else 0o644)
        git('update-index', '--add', '--cacheinfo', mode + ',' + blob + ',' + p)
    primary_paths = set(state['primary'])
    tracked_modules = git('ls-files', '--', 'make/sections').splitlines()
    for path in tracked_modules:
        if path not in primary_paths:
            git('update-index', '--force-remove', path)
    # Relocated recipes retain source whitespace byte for byte.
    git('diff', '--cached', '--check', '--', '.', ':!make/sections/**')
    print(git('diff', '--cached', '--stat'))
    for p, text in state['primary'].items():
        assert git('show', ':' + p) == text
    if args.mode == 'stage':
        print('Staged the primary-branch Makefile split; review it before publish-makefile-split')
        return
    print(git('commit', '-m', 'refactor(make): organize targets into workflow modules'))
    print(git('push', remote, 'HEAD:' + primary))
    assert identity()[3] == git('rev-parse', 'HEAD').strip()


if __name__ == '__main__':
    main()
