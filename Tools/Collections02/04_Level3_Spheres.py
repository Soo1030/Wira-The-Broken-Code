from pathlib import Path
import importlib.util

def main():
    path=Path(__file__).resolve().with_name('collection_presets.py')
    spec=importlib.util.spec_from_file_location('wira_collection_presets',path)
    module=importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    module.apply(3)

main()
