import time
import pygame
from .jsonio import load

class Window:
    def __init__(self, path):
        pygame.init()

        self.config = load(path)

        self.start = time.time()
        self.last = time.time()
        self.tfps = self.config['fps']
        self.dt = 1 / self.tfps
        self.DT_MAX = 0.1
        self.fps = self.tfps
        self._avgfps = [0, []]

        self.clock = pygame.Clock()

    @property
    def avg_fps(self):
        return self._avgfps[0]

    def update(self):
        self.clock.tick(self.tfps)

        frame_time = time.time()
        self.dt = min(frame_time - self.last, self.DT_MAX)
        self.last = frame_time
        self.fps = 1.0 / self.dt
        self._avgfps[1].append(self.fps)
        self._avgfps[0] = sum(self._avgfps[1]) / len(self._avgfps[1])
