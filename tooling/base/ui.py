import pygame
import random
from .vfx.particle import Particle

class UIBox:
    pygame.font.init()
    font = pygame.font.SysFont("Arial", 12)
    def __init__(self, pos, size, color, tcolor, clickable, buffered):
        self.pos = pos
        self.size = size
        self.color = color
        self.text_color = tcolor

        self.clickable = clickable
        self.buffered = buffered
        self.buffer = ""
        self.particles = []

    def write_buffer(self, text):
        self.buffer += text
        for _ in range(random.randint(1, 5)):
            lifetime = random.random() * 2
            decay = random.random() * 5
            color = (random.random() * 155 + 100, random.random() * 50 + 200, random.random() * 25 + 220), 
            speed = random.random() * 150
            angle = random.random() * 3.14159253 * 2
            self.particles.append(Particle([self.pos[0] + (len(self.buffer) * 5) + 2, self.pos[1] + self.size[1]], lifetime, decay, color, speed, angle))

    def del_buffer(self, backspaces):
        self.buffer = self.buffer[0:(len(self.buffer)-backspaces)]

    def colliding(self, pos):
        return self.rect.collidepoint(pos[0], pos[1])

    def update(self, dt):
        for p in self.particles.copy():
            if (p.update(dt)):
                self.particles.remove(p)


    @property
    def rect(self):
        return pygame.Rect(self.pos[0], self.pos[1], self.size[0], self.size[1])

    def render(self, screen):

        pygame.draw.rect(screen, self.color, self.rect, border_radius=3)
        # draw text on top
        text = self.font.render(self.buffer, True, self.text_color)
        screen.blit(text, (self.pos[0] + 5, self.pos[1] + 5))

        for p in self.particles:
            p.render(screen)

