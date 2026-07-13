
import pygame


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

    def write_buffer(self, text):
        self.buffer += text

    def colliding(self, pos):
        return self.rect.collidepoint(pos[0], pos[1])

    @property
    def rect(self):
        return pygame.Rect(self.pos[0], self.pos[1], self.size[0], self.size[1])

    def render(self, screen):
        pygame.draw.rect(screen, self.color, self.rect, border_radius=3)
        # draw text on top
        text = self.font.render(self.buffer, True, self.text_color)
        screen.blit(text, (self.pos[0] + 5, self.pos[1] + 5))
