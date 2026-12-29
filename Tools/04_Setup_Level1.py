# Execute via UE File > Execute Python Script in the NEW project.
import importlib.util
from pathlib import Path
_spec=importlib.util.spec_from_file_location('wira_clean_tools',str(Path(__file__).resolve().with_name('clean_maps.py')))
_module=importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(_module)
_module.configure(False)
