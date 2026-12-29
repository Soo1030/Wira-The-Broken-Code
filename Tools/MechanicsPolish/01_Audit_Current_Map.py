from pathlib import Path
import importlib.util

def main():
    path = Path(__file__).resolve().with_name('audit_map.py')
    spec = importlib.util.spec_from_file_location('wira_polish_map_audit', path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    module.run()

main()
