from tooling.debugger.debugger import debug, debug_flag_list

def help_cmd(argv):
    print("Mint commands\n")
    for k in commands.keys():
        print(f"{k}")
        map = commands[k][1]
        for fl in map:
            if ("__skip_flag" in fl):
                print(f"\t{map[fl]}")
            else:
                print(f"\t--{fl:<20}{map[fl]}")
# This will be expanded to be a hashmap -> hashmap so we can have flags in the future.
commands = {
    "debug": (debug, debug_flag_list),
    "help": (help_cmd, {"__skip_flag": "Displays this message"})
}

def main(argv):
    if (len(argv) == 0):
        print("Expected format: mint <command>\n")
        return

    cmd = argv[0]
    if (cmd in commands):
        fn = commands[cmd][0]
        fn(argv)
    else:
        print(f"{cmd} is not a mint command. See mint help for a list of commands.")

