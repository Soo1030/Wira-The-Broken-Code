from pathlib import Path
import importlib.util

def main():
    spec=importlib.util.spec_from_file_location('wira_puzzles04',Path(__file__).resolve().with_name('puzzle_setup.py'))
    module=importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    module.place(2)

main()
