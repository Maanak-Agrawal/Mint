import pygame
import subprocess
import random
import sys
from tooling.base.jsonio import *
from tooling.base.fio import *
from tooling.base.input import *
from tooling.base.ui import *
from tooling.base.window import *
from tooling.base.vfx.particle import *
from .log import *

debug_flag_list = {
    "logf": "Should be followed by 1 or more log folders to be searched when finding logs. data/logs is always present",
    "logs": "Should be followed by 1 or more log files (relative path). Each of these logs will be visible when running the debugger",
    "severity": "The level of debugging each logger will recieve. The order should match the order that logs are passed in with the --logs flag",
    "clean": "This will force a clean rebuild of mint",
    "mintonly": "Whenever this is present, the log viewer will not run automatically. This will launch Mint in debug mode",
    "debuggeronly": "Whenever this is present, the log viewer will run, but not Mint",
}

class Program():
    def __init__(self, args):
        # Parse arguements to get flags
        flags = {}
        cur_flag = None
        for fl in args:
            if (fl == "debug"):
                continue
            if (fl[0:2] == "--"):
                cur_flag = fl[2:len(fl)]
                flags[cur_flag] = []
                continue
            flags[cur_flag].append(fl)


        config = "tooling/debugger/config.json"
        self.window = Window(config)
        self.input = Input(config)
        self.screen = pygame.display.set_mode((800, 800));
        pygame.display.set_caption("Mint Debugger")
        self.display = pygame.Surface((400, 400))

        log_folders = ["data/logs"]
        if ("logf" in flags):
            for logf in flags["logf"]:
                log_folders.append(logf)

        self.logs = []
        if ("logs" in flags):
            for log in flags["logs"]:
                found = False
                for folder in log_folders:
                    if (recurse_search(folder, log)):
                        found = True
                        self.logs.append(Log(log, folder))
                        break;

                if (not found):
                    print(f"Could not find {log} in registered folders {log_folders}")

        self.search_bar = UIBox((100, 25), (200, 22), (125, 125, 125), (140, 165, 140), False, False)
        self.particles = []

    def exit_program(self):
        for log in self.logs:
            log.close()
        pygame.quit()
        sys.exit()

    def run(self):
        self.exit_program()
        while True:
            self.window.update()
            self.input.update(self.window.dt)
            if (self.input['quit']):
                self.exit_program()

            if (self.input.pressed('select')):
                for _ in range(1000):
                    lifetime = random.random() * 5
                    decay = random.random() / 50
                    color = (random.random() * 155 + 100, random.random() * 50 + 200, random.random() * 25 + 220), 
                    speed = random.random() * 135
                    angle = random.random() * math.pi * 2
                    self.particles.append(Particle([200, 200], lifetime, decay, color, speed, angle))
                if (self.search_bar.colliding(self.input.mouse.screen_pos)):
                    self.input.write_buff_toggle()
                    self.input.link_uibox(self.search_bar)


            for p in self.particles.copy():
                if (p.update(self.window.dt)):
                    self.particles.remove(p)
            self.search_bar.update(self.window.dt)
            self.render()

    def render(self):
        self.screen.fill((0, 0, 0))
        self.display.fill((0, 0, 0))

        self.search_bar.render(self.display)
        for p in self.particles:
            p.render(self.display)

        self.screen.blit(pygame.transform.scale2x(self.display), (0, 0))
        pygame.display.flip()


# I'm disabling the python program for now; I dont see the use in it for now. I want to do some other dev work for a bit before returning.
def debug(args):

    if ("--mintonly" in args):
        if ("--clean" in args):
            subprocess.run(["shell/clean.sh"])
        run_mint()
    elif ("--debuggeronly" in args):
        Program(args).run()
    else:
        run_mint()
        Program(args).run()


def run_mint():
    subprocess.run(["shell/dbuild.sh"],)
    subprocess.Popen(["shell/run.sh"],)


if __name__ == "__main__":
    debug([])
