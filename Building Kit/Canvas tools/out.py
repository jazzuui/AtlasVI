"""Where the finished files go."""
import os

SETTINGS, CHECKED = 'common', 'commoncrc'   # the game asks for its settings under one of these two names, never under both (seen in a test game of version 1.0.2.1)


def _put(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as h:
        h.write(data)
    return 1


def stream(world, name, data):
    return _put(os.path.join(world, 'stream', name), data)


def setting(world, name, data, where=SETTINGS):
    return _put(os.path.join(world, where, *name.split('/')), data)


def data(world, name, content):
    return _put(os.path.join(world, 'platform', *name.split('/')) + '.zmt', content)
