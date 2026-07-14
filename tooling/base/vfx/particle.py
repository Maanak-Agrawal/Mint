import pygame
import math

class Particle:
    def __init__(self, pos, lifetime, decay, color, speed, angle):
        self.pos = pos
        self.lifetime = lifetime
        self.decay = decay
        self.color = color
        self.angle = angle
        self.speed = speed

    def update(self, dt):
        self.pos[0] += math.cos(self.angle) * self.speed * dt
        self.pos[1] += math.sin(self.angle) * self.speed * dt
        self.speed -= self.decay
        self.lifetime -= dt

        return self.lifetime <= 0 or self.speed <= 0

    def render(self, surface):
        surf = pygame.Surface((self.lifetime * 2, self.lifetime * 2))
        pygame.draw.circle(surf, self.color, (self.lifetime, self.lifetime), self.lifetime * 2)
        surf.set_colorkey((0, 0, 0))
        surface.blit(surf, self.pos);

