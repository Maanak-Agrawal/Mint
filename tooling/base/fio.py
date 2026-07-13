import pathlib

def recurse_search(path, file):
    return pathlib.Path(path).rglob(file)

def fopen(path, usage):
    return open(path, usage)
