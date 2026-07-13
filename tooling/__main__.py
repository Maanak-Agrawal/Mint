from sys import argv

from .main import main

if __name__ == "__main__":
    # cut out the first argument which is just the excecutable/module name
    main(argv[1:])
