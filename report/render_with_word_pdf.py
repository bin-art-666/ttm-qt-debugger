from pathlib import Path
import importlib.util, os, shutil, sys
qa=Path(__file__).parent
deps=Path(sys.executable).parent.parent
os.environ['PATH']=str(deps/'native/poppler/Library/bin')+os.pathsep+os.environ['PATH']
os.environ['TEMP']=str(qa/'temp');os.environ['TMP']=str(qa/'temp')
(qa/'temp').mkdir(exist_ok=True)
path=Path(r'C:\Users\wuwei\.codex\plugins\cache\openai-primary-runtime\documents\26.1112.11217\skills\documents\render_docx.py')
spec=importlib.util.spec_from_file_location('render_docx',path)
module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
pdf=Path(sys.argv[2]).resolve()
def convert(doc_path,user_profile,convert_tmp_dir,stem,verbose):
    out=Path(convert_tmp_dir)/(stem+'.pdf');shutil.copyfile(pdf,out)
    return str(out),'PDF exported read-only by Microsoft Word; packaged rasterizer used.'
module.convert_to_pdf=convert
module.rasterize(str(Path(sys.argv[1]).resolve()),str(Path(sys.argv[3]).resolve()),120,verbose=False,emit_pdf=False)
