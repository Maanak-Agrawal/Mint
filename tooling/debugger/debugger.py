import pygame
import sys
from tooling.base.io import *
from tooling.base.input import *
from tooling.base.ui import *
from tooling.base.window import *

def exit_program():
    pygame.quit()
    sys.exit()

class Program():
    def __init__(self):
        super().__init__()
        config = "tooling/debugger/config.json"
        self.window = Window(config)
        self.input = Input(config)
        self.screen = pygame.display.set_mode((800, 800));
        pygame.display.set_caption("Mint Debugger")

    def run(self):
        while True:
            self.window.update()
            self.input.update()
            if (self.input['quit']):
                exit_program()

def debug(args):
    Program().run()

if __name__ == "__main__":
    debug([])
