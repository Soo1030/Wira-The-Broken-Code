from pathlib import Path
import importlib.util

def main():
    spec=importlib.util.spec_from_file_location("wira_rooms06",Path(__file__).resolve().with_name("rooms_setup.py"))
    module=importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    module.build(1)

main()
