# Moneyminds Chatbot API (Llama 3.1 8B + free embeddings)

- LLM: `llama3.1:8b-instruct-q4_0` through Ollama on your machine.
- Embeddings: `llama-text-embed-v2` (1024 dims), hosted free by Pinecone. No OpenAI key needed.
- Pinecone indexes: `chatbot-knowledge-base` (courses) and `faq-data` (FAQ), cosine, 1024 dims, aws us-east-1. They are created automatically on startup if missing.

## Setup
```bash
python -m venv venv && source venv/bin/activate   # Windows: venv\Scripts\activate
pip install -r requirements.txt
ollama pull llama3.1:8b-instruct-q4_0   
python moneyminds_chatbot.py            # serves http://localhost:8000
```

## Load data
```bash
curl -X POST -F "file=@data/course_knowledge.xlsx" http://localhost:8000/insert_course_excel/
curl -X POST -F "file=@data/faq.csv" http://localhost:8000/insert_faq/
```
`/insert_data/` (nested campus > course > module > lesson JSON) still works for full course exports.

## Chat
WebSocket `ws://localhost:8000/user_query`: send the question as text, the answer streams back word by word.
