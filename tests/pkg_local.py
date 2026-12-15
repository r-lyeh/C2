#!/usr/bin/env python3
"""c2 pkg and #import "https://github.com/...", against a GitHub made of files (file:// URLs: the
search, the repositories, their commits and tarballs).  Run by tests/test.py with the c2 suite; alone:
python tests/pkg_local.py [path/to/c2]."""
import io, json, os, shutil, subprocess, sys, tarfile, tempfile


def _tarball(path, top, files):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with tarfile.open(path, 'w:gz') as t:
        for name, text in files.items():
            data = text.encode()
            info = tarfile.TarInfo(top + '/' + name)
            info.size = len(data)
            t.addfile(info, io.BytesIO(data))


def _json(path, obj):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'w').write(json.dumps(obj))


def _github(root):
    api, tar = os.path.join(root, 'api'), os.path.join(root, 'tar')
    q = 'repositories_q_topic_%s_sort_name_order_asc_per_page_100'   # (file:// names: ? & = : as _)
    _json(os.path.join(api, 'search', q % 'c2-package'), {'items': [
        {'full_name': 'alice/vec2', 'owner': {'login': 'alice', 'description': 'no'}, 'description': '2D vectors, "fast"'}]})
    _json(os.path.join(api, 'search', q % 'c2-package-dev'), {'items': [
        {'full_name': 'bob/noise', 'description': 'noise'}]})
    _json(os.path.join(api, 'repos', 'alice', 'vec2', 'index.json'), {'default_branch': 'main', 'topics': ['math', 'c2-package']})
    _json(os.path.join(api, 'repos', 'bob', 'noise', 'index.json'), {'default_branch': 'master', 'topics': ['c2-package-dev']})
    _json(os.path.join(api, 'repos', 'alice', 'vec2', 'commits', 'main'), {'sha': 'a1a1a1a1a1a1a1', 'parents': [{'sha': 'x'}]})
    _json(os.path.join(api, 'repos', 'bob', 'noise', 'commits', 'master'), {'sha': 'c3c3c3c3c3c3c3'})
    _tarball(os.path.join(tar, 'alice', 'vec2', 'tar.gz', 'a1a1a1a1a1a1a1'), 'vec2-a1', {'vec2.c2':
        '[[export]] typedef struct { float x, y; } vec2;\n'
        '[[export]] vec2 vec2_add(vec2 a, vec2 b) { return (vec2){a.x + b.x, a.y + b.y}; }\n'})
    _tarball(os.path.join(tar, 'bob', 'noise', 'tar.gz', 'c3c3c3c3c3c3c3'), 'noise-c3', {'index.c2': '[[export]] int noise(int x) { return x + 1; }\n'})
    _tarball(os.path.join(tar, 'bob', 'noise', 'tar.gz', 'e5e5e5e5e5e5e5'), 'noise-e5', {'index.c2': '[[export]] int noise(int x) { return x + 2; }\n'})
    _json(os.path.join(api, 'repos', 'bob', 'noise', 'commits', 'c3c3c3c3c3c3c3'), {'sha': 'c3c3c3c3c3c3c3'})
    _json(os.path.join(api, 'repos', 'carol', 'shapes', 'index.json'), {'default_branch': 'main', 'topics': ['c2-package']})
    _json(os.path.join(api, 'repos', 'carol', 'shapes', 'commits', 'main'), {'sha': 'f6f6f6f6f6f6f6'})
    _tarball(os.path.join(tar, 'carol', 'shapes', 'tar.gz', 'f6f6f6f6f6f6f6'), 'shapes-f6', {'shapes.c2':   # needs bob/noise, pinned
        '#import "https://github.com/bob/noise@c3c3c3c3c3c3c3"\n[[export]] int sides(int x) { return noise(x) * 10; }\n'})
    _tarball(os.path.join(tar, 'dave', 'plain', 'tar.gz', 'HEAD'), 'plain-HEAD', {'plain.c2':   # no API answer for it
        '[[export]] int plain(void) { return 5; }\n'})
    url = lambda p: 'file://' + ('/' if p[0] != '/' else '') + p.replace('\\', '/')
    return url(api), url(tar)


def run(c2):
    """[(name, ok, why)]"""
    root = tempfile.mkdtemp(prefix='c2-pkg-')
    api, tar = _github(os.path.join(root, 'github'))
    env = dict(os.environ, C2_PKG_API=api, C2_PKG_TAR=tar, C2_PKG_DIR=os.path.join(root, 'pkgs'))
    env.pop('GITHUB_TOKEN', None)
    proj = os.path.join(root, 'proj')
    os.makedirs(proj)
    main = os.path.join(proj, 'main.c2')
    open(main, 'w').write('#import "https://github.com/bob/noise"\n#import "pkg/vec2"\n'
                          'int main() { vec2 v = vec2_add((vec2){1, 2}, (vec2){3, 4}); printf("%g %g %d\\n", v.x, v.y, noise(7)); return 0; }\n')
    lock = os.path.join(proj, 'c2.lock')
    main2 = os.path.join(proj, 'pinned.c2')
    sh = lambda *a: subprocess.run([c2] + list(a), capture_output=True, text=True, env=env, cwd=proj, timeout=120)
    out = []
    def check(name, r, want, where='out'):
        text = r.stdout if where == 'out' else r.stderr
        out.append((name, want in text, 'wanted %r in %r' % (want, (r.stdout + r.stderr)[-300:])))
    check('dir', sh('pkg', 'dir'), '[ ] pkg     alice/vec2')
    check('dir: description', sh('pkg', 'dir'), '2D vectors, "fast"')
    check('add', sh('pkg', 'add', 'alice/vec2'), '[x] added alice/vec2 a1a1a1a1a1a1 into pkg/vec2')
    check('add again', sh('pkg', 'add', 'alice/vec2'), 'already in pkg')
    check('bad name', sh('pkg', 'add', 'alice/../x'), "isn't a user/repo", 'err')
    r = sh('main.c2')                                  # a compile installs what's missing (says so on stderr)
    check('#import https://: installed', r, '4 6 8')
    check('#import https://: said so', r, 'fetching github.com/bob/noise', 'err')
    out.append(('no c2.lock', not os.path.exists(lock), 'a compile wrote c2.lock'))
    check('add: experimental, pkg/dev/', sh('pkg', 'add', 'bob/noise'), 'already in pkg/dev')
    check('#import https://', sh('main.c2'), '4 6 8')
    check('dir: installed', sh('pkg', 'dir'), '[x] pkg/dev bob/noise')
    _json(os.path.join(root, 'github', 'api', 'repos', 'bob', 'noise', 'commits', 'master'), {'sha': 'e5e5e5e5e5e5e5'})
    check('syn: a newer commit', sh('pkg', 'syn', '*'), '[x] updated bob/noise e5e5e5e5e5e5')
    check('after syn: the new commit', sh('main.c2'), '4 6 9')
    open(main2, 'w').write('#import "https://github.com/bob/noise@v1"\nint main() { printf("%d\\n", noise(1)); return 0; }\n')
    check('#import @ref: none such', sh('pinned.c2'), "couldn't install it (above): c2 pkg add bob/noise@v1", 'err')
    check('del', sh('pkg', 'del', 'bob/noise'), '[x] deleted bob/noise')
    check('#import https://: deleted, again', sh('main.c2'), '4 6 9')
    open(os.path.join(proj, 'util.c2'), 'w').write('#import "https://github.com/carol/shapes"\n[[export]] int twice(int x) { return 2 * sides(x); }\n')
    open(os.path.join(proj, 'all.c2'), 'w').write('#import "util"\nint main() { printf("%d\\n", twice(1)); return 0; }\n')
    check('add main.c2: its modules, their packages, theirs', sh('pkg', 'add', 'all.c2'), '[x] added carol/shapes')
    check('add main.c2: a dependency, pinned', sh('pkg', 'dir'), '[x] pkg/dev bob/noise')
    check('add main.c2: then it builds', sh('all.c2'), '40')
    check('add main.c2: again', sh('pkg', 'add', 'all.c2'), 'already in pkg')
    check('del: not ours', sh('pkg', 'del', 'carol/vec2'), 'not installed by c2 pkg')
    r = sh('pkg', 'add', 'dave/plain')                 # GitHub's API not answering (its hourly limit): the tarball alone
    check("add: the API didn't answer", r, '[x] added dave/plain HEAD into pkg/dev/plain')
    check("add: the API didn't answer, said so", r, "GitHub's API didn't answer", 'err')
    check('add: no such repository', sh('pkg', 'add', 'dave/none'), 'dave/none: not found', 'err')
    check('new', sh('pkg', 'new', 'geom'), '[x] geom/')
    check('new: its demo', sh(os.path.join('geom', 'demo.c2')), '42')
    check('new: its test', sh(os.path.join('geom', 'test.c2')), '2/2 passed')
    check('new: there already', sh('pkg', 'new', 'geom'), 'already exists', 'err')
    check('new: a C name', sh('pkg', 'new', '3d'), 'a C name', 'err')
    check("new: not 'dev'", sh('pkg', 'new', 'Dev'), "'dev' can't be a package's name", 'err')
    check("add: not 'dev'", sh('pkg', 'add', 'erin/dev'), "'dev' can't be a package's name", 'err')
    out.append(('folders: pkg/, pkg/dev/', os.path.isdir(os.path.join(root, 'pkgs', 'pkg', 'vec2')) and
                os.path.isdir(os.path.join(root, 'pkgs', 'pkg', 'dev', 'plain')), os.listdir(os.path.join(root, 'pkgs'))))
    shutil.rmtree(root, ignore_errors=True)
    return out


if __name__ == '__main__':
    c2 = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', 'c2')
    bad = 0
    for name, ok, why in run(os.path.abspath(c2)):
        print(('ok   ' if ok else 'FAIL ') + name + ('' if ok else ': ' + why))
        bad += not ok
    sys.exit(1 if bad else 0)
