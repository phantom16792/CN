# CN Lab API
Run locally:  pip install -r requirements.txt && uvicorn app.main:app --reload
Docs: http://127.0.0.1:8000/docs
GET /experiment/1            -> downloads exp01.py
GET /experiment/1?view=true  -> shows code as text
Deploy (Render): push to GitHub > New Web Service > build `pip install -r requirements.txt`, start `uvicorn app.main:app --host 0.0.0.0 --port $PORT`
