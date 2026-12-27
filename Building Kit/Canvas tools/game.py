"""Reads single packs and files out of the person's own game. The game is only read, never changed."""
import json
import os
import shutil
import subprocess

import names


class Trouble(Exception):
    """something is not as it should be; the words are for the person"""


def other_form(what):
    return Trouble('Your game has %s in another form than expected. These tools are made for version 1.0.2.1 of the game.' % what)


class Game:
    def __init__(self, settings, sizes, work):
        self.s, self.sizes, self.work = settings, sizes, work

    def _run(self, *a, quiet=False):
        r = subprocess.run([self.s.cli, *a], capture_output=True, text=True, encoding='utf-8', errors='replace', env=dict(os.environ, OPENRAGE_GTA6_EXE=self.s.exe),
                           creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
        if r.returncode:
            if quiet:
                return None
            raise Trouble('OpenRage could not do its part (%s): %s' % (' '.join(a[:2]), (r.stderr or r.stdout).strip()[-600:]))
        return r.stdout

    def _unpack(self, archive, to, *what, quiet=False):
        """unpacks something into a folder of the work folder, once"""
        if not os.path.isfile(to + '.done'):
            shutil.rmtree(to, ignore_errors=True)
            os.makedirs(to)
            if self._run('rpf9', 'extract', os.path.join(self.s.game, archive), to, *what, '--decrypt', '--names', self.s.names, '--exe', self.s.exe, quiet=quiet) is None:
                return None
            open(to + '.done', 'w').close()
        return to

    def _folder(self, archive, *more):
        return os.path.join(self.work, 'from the game', archive.replace('.', '_'), *more)

    def take(self, archive, inner):
        """unpacks one pack that lies inside an archive and gives back the folder"""
        return self._unpack(archive, self._folder(archive, *inner.split('/')), inner)

    def path(self, archive, name):
        """unpacks one loose file of an archive and gives back where it lies. OpenRage does not know every name, so it is also asked for by its number"""
        for part in (name, names.file(name)):
            d = self._unpack(archive, self._folder(archive, 'files', names.file(name) + (' n' if part != name else '')), '--entry', part, quiet=True)
            found = [os.path.join(a, f) for a, _, F in os.walk(d) for f in F] if d else []
            if len(found) == 1:
                return found[0]
        raise Trouble('The file "%s" was not found in %s of your game. These tools are made for version 1.0.2.1 of the game.' % (name, archive))

    def file(self, archive, name):
        with open(self.path(archive, name), 'rb') as h:
            return h.read()

    def one(self, archive, inner, name):
        """a single file out of a pack that lies inside an archive"""
        for part in (names.file(name), name):
            d = self._unpack(archive, self._folder(archive, 'single', part), inner, '--entry', part, quiet=True)
            found = [os.path.join(a, f) for a, _, F in os.walk(d) for f in F] if d else []
            if len(found) == 1:
                with open(found[0], 'rb') as h:
                    return h.read()
        raise other_form('the file %s' % name)

    def numbers(self, archive, inner):
        """what lies in a pack: [(number, kind, name or '')]"""
        text = self._run('rpf9', 'list', os.path.join(self.s.game, archive), inner, '--json', '--names', self.s.names, '--exe', self.s.exe)
        return [(int(e['hash'], 16), e['kind'], e['name'] or '') for e in json.loads(text)]

    def as_text(self, path):
        """a data file of the game as readable text"""
        to = os.path.join(self.work, 'texts', os.path.basename(path) + '.xml')
        os.makedirs(os.path.dirname(to), exist_ok=True)
        self._run('meta', 'to-xml', path, to, '--anyway')
        with open(to, encoding='utf-8') as h:
            return h.read()

    def from_text(self, text, like):
        """the other way round; `like`: the game's own file of that kind"""
        to = os.path.join(self.work, 'texts', os.path.basename(like) + ' new')
        with open(to + '.xml', 'w', encoding='utf-8', newline='\n') as h:
            h.write(text)
        self._run('meta', 'from-xml', to + '.xml', to, '--like', like)
        with open(to, 'rb') as h:
            return h.read()
