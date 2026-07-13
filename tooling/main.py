from tooling.debugger.debugger import debug

def help_cmd(argv):
    for k in commands.keys():
        print(f"Command:\t{k}")

# This will be expanded to be a hashmap -> hashmap so we can have flags in the future.
commands = {
    "debug": debug,
    "help": help_cmd
}

def main(argv):
    if (len(argv) == 0):
        print("Expected format: mint <command>\n")
        return

    cmd = argv[0]

    if (cmd in commands):
        fn = commands[cmd]
        fn(argv)
    else:
        print(f"{cmd} is not a mint command. See mint help for a list of commands.")

