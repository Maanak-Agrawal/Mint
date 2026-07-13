from tooling.base.fio import *

class Log:
    def __init__(self, file, folder):
        self.abs_path = folder + '/' + file
        self.file_name = file
        self.file = fopen(self.abs_path, 'r')
        self.lines = 1000

    def close(self):
        self.file.close()


