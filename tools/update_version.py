#!/usr/bin/env python3
"""Sets the tinypbrt version in every place that holds it and adds its section to CHANGELOG.md.

Usage: python3 tools/update_version.py vX.Y.Z (or X.Y.Z)
Changes CMakeLists.txt (project()), src/include/tinypbrt/detail/version.h (TPBRT_VERSION_MAJOR/MINOR/PATCH), README.md
and examples/cpm_project/CMakeLists.txt (the CPM, FetchContent and find_package examples, like cmake/version_sync.cmake
does when configuring). The new CHANGELOG.md section gets Added, Changed and Fixed headings: fill them in and remove
the empty ones before the release (the release notes are taken from this section).
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parents[1]


def read(path):
    """Text of the file with its line endings (LF or CRLF) kept."""
    with open(ROOT / path, encoding='utf-8', newline='') as file:
        return file.read()


def write(path, text):
    with open(ROOT / path, 'w', encoding='utf-8', newline='') as file:
        file.write(text)


def replace(path, pattern, value, count=1):
    """Replaces group 1 of every match of pattern by value: exactly count matches, or at least one for count=None."""
    text = read(path)
    matches = list(re.finditer(pattern, text, flags=re.MULTILINE))
    if (len(matches) != count) if count is not None else not matches:
        sys.exit(f'{path}: expected {count or "some"} match(es) of {pattern!r}, found {len(matches)}')
    for match in reversed(matches):
        text = text[:match.start(1)] + value + text[match.end(1):]
    write(path, text)


def main():
    match = re.fullmatch(r'v?(\d+)\.(\d+)\.(\d+)', sys.argv[1] if len(sys.argv) == 2 else '')
    if not match:
        sys.exit('usage: python3 tools/update_version.py vX.Y.Z')
    major, minor, patch = (int(part) for part in match.groups())
    version = f'{major}.{minor}.{patch}'
    major_minor = f'{major}.{minor}'

    replace('CMakeLists.txt', r'^project\(tinypbrt VERSION (\d+\.\d+\.\d+)', version)
    for name, value in (('MAJOR', major), ('MINOR', minor), ('PATCH', patch)):
        replace('src/include/tinypbrt/detail/version.h', rf'^#define TPBRT_VERSION_{name} (\d+)$', str(value))
    # the same forms as cmake/version_sync.cmake (GIT_TAG main or a commit hash is left alone)
    replace('README.md', r'tinypbrt@v(\d+\.\d+\.\d+)', version, None)
    replace('README.md', r'GIT_TAG\s+v(\d+\.\d+\.\d+)', version, None)
    replace('README.md', r'git tag `v(\d+\.\d+\.\d+)', version, None)
    replace('README.md', r'find_package\(tinypbrt(?:_cpp)?\s+(\d+\.\d+(?:\.\d+)?)', major_minor, None)
    replace('examples/cpm_project/CMakeLists.txt', r'GIT_TAG\s+v(\d+\.\d+\.\d+)', version)

    text = read('CHANGELOG.md')
    if re.search(rf'^## {re.escape(version)}\r?$', text, flags=re.MULTILINE):
        print(f'CHANGELOG.md already has section {version}')
    else:
        newline = '\r\n' if '\r\n' in text else '\n'
        section = f'## {version}\n\n### Added\n\n### Changed\n\n### Fixed\n\n'.replace('\n', newline)
        first = re.search(r'^## ', text, flags=re.MULTILINE)
        position = first.start() if first else len(text)
        write('CHANGELOG.md', text[:position] + section + text[position:])
        print(f'CHANGELOG.md: added section {version}, fill it in')
    print(f'version set to {version}')


if __name__ == '__main__':
    main()
