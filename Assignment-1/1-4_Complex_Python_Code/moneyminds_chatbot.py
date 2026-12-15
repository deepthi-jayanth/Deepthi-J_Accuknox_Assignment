from fastapi import (
    FastAPI,
    HTTPException,
    UploadFile,
    File,
    WebSocketDisconnect,
    WebSocket,
)

from pydantic import BaseModel
from dotenv import load_dotenv
from pinecone import Pinecone, ServerlessSpec
from typing import List
import pandas as pd
import os, json, asyncio
from langchain_core.embeddings import Embeddings
from langchain_community.vectorstores import Pinecone as PineconeVectorStore
from langchain_ollama import ChatOllama
from langchain.chains import RetrievalQA
from langchain.chains.conversation.memory import ConversationBufferWindowMemory
from langchain.agents import Tool, initialize_agent
from io import BytesIO

load_dotenv()
app = FastAPI()

PINECONE_API_KEY = os.getenv("PINECONE_API_KEY")
OLLAMA_MODEL = os.getenv("OLLAMA_MODEL", "llama3.1:8b-instruct-q4_0")
OLLAMA_BASE_URL = os.getenv("OLLAMA_BASE_URL", "http://localhost:11434")
EMBED_MODEL = os.getenv("EMBED_MODEL", "llama-text-embed-v2")
EMBED_DIM = int(os.getenv("EMBED_DIM", "1024"))
pc = Pinecone(api_key=PINECONE_API_KEY)
knowledge_index_name = os.getenv("KNOWLEDGE_INDEX_NAME", "chatbot-knowledge-base")
FAQ_index_name = os.getenv("FAQ_INDEX_NAME", "faq-data")
KNOWLEDGE_NAMESPACE = os.getenv("KNOWLEDGE_NAMESPACE") or None
FAQ_NAMESPACE = os.getenv("FAQ_NAMESPACE") or None


class PineconeHostedEmbeddings(Embeddings):
    """Embeddings from Pinecone's hosted inference API (free model, no local download)."""

    def __init__(self, model: str, dimension: int, batch_size: int = 96):
        self.model = model
        self.dimension = dimension
        self.batch_size = batch_size

    def _embed(self, texts: List[str], input_type: str) -> List[List[float]]:
        vectors = []
        for i in range(0, len(texts), self.batch_size):
            result = pc.inference.embed(
                model=self.model,
                inputs=texts[i : i + self.batch_size],
                parameters={
                    "input_type": input_type,
                    "truncate": "END",
                    "dimension": self.dimension,
                },
            )
            vectors.extend([item["values"] for item in result.data])
        return vectors

    def embed_documents(self, texts: List[str]) -> List[List[float]]:
        return self._embed(list(texts), "passage")

    def embed_query(self, text: str) -> List[float]:
        return self._embed([text], "query")[0]


def ensure_index(index_name: str):
    """Create the serverless index with the embedding model's dimension if it does not exist."""
    if index_name not in pc.list_indexes().names():
        pc.create_index(
            name=index_name,
            dimension=EMBED_DIM,
            metric="cosine",
            spec=ServerlessSpec(cloud="aws", region="us-east-1"),
        )
    return pc.Index(index_name)


Knowledge_index = ensure_index(knowledge_index_name)

embed = PineconeHostedEmbeddings(model=EMBED_MODEL, dimension=EMBED_DIM)
Kvectorstore = PineconeVectorStore(
    Knowledge_index, embed.embed_query, "text", namespace=KNOWLEDGE_NAMESPACE
)

llm = ChatOllama(model=OLLAMA_MODEL, base_url=OLLAMA_BASE_URL, temperature=0.0)
qa_gen_llm = ChatOllama(
    model=OLLAMA_MODEL,
    base_url=OLLAMA_BASE_URL,
    temperature=0.7,
    format="json",
    num_predict=1024,
)
paraphrase_llm = ChatOllama(
    model=OLLAMA_MODEL, base_url=OLLAMA_BASE_URL, temperature=0.7, num_predict=200
)
conversational_memory = ConversationBufferWindowMemory(
    memory_key="chat_history", k=7, return_messages=True
)
Kretriever = Kvectorstore.as_retriever(search_kwargs={"k": 15})
qa = RetrievalQA.from_chain_type(llm=llm, chain_type="stuff", retriever=Kretriever)
faq_index = ensure_index(FAQ_index_name)
Fvectorstore = PineconeVectorStore(
    faq_index, embed.embed_query, "text", namespace=FAQ_NAMESPACE
)
Fretriever = Fvectorstore.as_retriever(search_kwargs={"k": 15})
freqQA = RetrievalQA.from_chain_type(
    llm=llm, chain_type="stuff", retriever=Fvectorstore.as_retriever()
)


def log_tool(func):
    def wrapper(*args, **kwargs):
        print("---- TOOL INPUT ----")
        print(args, kwargs)
        result = func(*args, **kwargs)
        print("---- TOOL OUTPUT ----")
        print(result)
        return result

    return wrapper


def generate_question_answer_pairs(answer):
    """Generate both questions and answers in a single API call using the given answer."""
    response = qa_gen_llm.invoke(
        [
            (
                "system",
                "You are a helpful assistant.Do not add, guess, or assume any additional details beyond what is explicitly stated. Reply with JSON only.",
            ),
            (
                "user",
                f'Based on the following answer, generate between 3 and 10 simple questions directly related to it, along with specific answers derived explicitly from the original answer. Format the output as JSON with keys "questions" and "answers" (two lists of strings of the same length):\n\nAnswer: {answer}\n\nExample Output Format: {{"questions": ["Question 1", "Question 2"], "answers": ["Answer 1", "Answer 2"]}}',
            ),
        ]
    )

    try:
        response_data = json.loads(response.content.strip())
    except json.JSONDecodeError:
        print(
            "Skipping generated pairs, model did not return valid JSON:",
            response.content[:200],
        )
        return []
    questions = [
        q
        for q in response_data.get("questions", [])
        if isinstance(q, str) and q.strip()
    ]
    answers = [
        a for a in response_data.get("answers", []) if isinstance(a, str) and a.strip()
    ]

    question_answer_pairs = [
        {"question": q, "answer": a} for q, a in zip(questions, answers)
    ]

    return question_answer_pairs


def paraphrase_questions(question_answer_pairs):
    def remove_serial_number(text):
        # Removes leading numbers and periods (e.g., "1. " or "2. ")
        return text.lstrip("1234567890. ").strip()

    """Paraphrase each question in the question-answer pairs and add variations."""
    for pair in question_answer_pairs:
        original_question = pair["question"]
        response = paraphrase_llm.invoke(
            [
                (
                    "system",
                    "You are a helpful assistant.Do not add, guess, or assume any additional details beyond what is explicitly stated. ",
                ),
                (
                    "user",
                    f"Generate between 2 and 5 paraphrased versions of the following question:\n{original_question}\nReply with only the paraphrased questions, one per line, with no introduction or extra text.\nParaphrased Questions:",
                ),
            ]
        )
        paraphrased_questions = [
            remove_serial_number(q.strip().lstrip("-*• "))
            for q in response.content.strip().split("\n")
            if q.strip()
        ]

        # To drop any lines such as "Here are 3 paraphrased versions:"
        paraphrased_questions = [
            q for q in paraphrased_questions if q and not q.endswith(":")
        ]
        if paraphrased_questions:
            pair["question"] = (
                pair["question"] + " or " + " or ".join(paraphrased_questions)
            )
    return question_answer_pairs


tools = [
    Tool(
        name="Courses knowledge",
        func=qa.run,
        description="""
        'use this tool when answering about'
        ' the campuses, courses, modules etc'
        'provide accurate information about the courses in points'
        'summerize the response into simple and structured response'
        'only give related answers, do not go out of context'
        'DO NOT MAKE UP ANSWERS'
        'Do not fabricate answers if the information is not found.'
        """,
    ),
    Tool(
        name="General knowledge",
        func=freqQA.run,
        description="""
        'use this tool when answering about'
        ' general inquiries like people , moneyminds, vault, M2 etc'
        'provide accurate information'
        'summerize the response into simple and structured response'
        'only give related answers, do not go out of context'
        'DO NOT MAKE UP ANSWERS'
        'Do not fabricate answers if the information is not found.'
      
        """,
    ),
]

agent = initialize_agent(
    tools=tools,
    llm=llm,
    max_iterations=5,
    memory=conversational_memory,
    verbose=True,
    handle_parsing_errors=True,  # Since this is a small model, it sometimes breaks the agent's JSON format; so retry instead of failing
    agent="chat-conversational-react-description",
    agent_kwargs={
        "prefix": (
            "You are a highly professional and polite chatbot specializing in providing domain-specific information. "
            "Always ensure your responses are accurate, concise, and structured. "
            "Base your answers strictly on the provided context and retrieved information."
            "Respond as if you have complete knowledge of the domain, but avoid fabricating information if the requested data is unavailable."
        ),
        "suffix": (
            "Remember to only provide domain-specific information. "
            "Do not mention external data sources or retrieval mechanisms in your responses. "
            "Conclude your responses politely, and ask if the user needs further assistance."
        ),
    },
)

dynamic_prompt = "Assistant doesn't know about anything and should use a tool for questions about these topics "
fixed_prompt = f"""Assistant is a large language model.

Assistant is designed to be able to assist with a wide range of tasks, from answering simple questions to providing in-depth explanations and discussions on a wide range of topics. As a language model, Assistant is able to generate human-like text based on the input it receives, allowing it to engage in natural-sounding conversations and provide responses that are coherent and relevant to the topic at hand.

{dynamic_prompt}

Assistant is constantly learning and improving, and its capabilities are constantly evolving. It is able to process and understand large amounts of text, and can use this knowledge to provide accurate and informative responses to a wide range of questions. Additionally, Assistant is able to generate its own text based on the input it receives, allowing it to engage in discussions and provide explanations and descriptions on a wide range of topics.

Overall, Assistant is a powerful system that can help with a wide range of tasks and provide valuable insights and information on a wide range of topics. Whether you need help with a specific question or just want to have a conversation about a particular topic, Assistant is here to assist.
"""
agent.agent.llm_chain.prompt.messages[0].prompt.template = fixed_prompt


class Query(BaseModel):
    query: str


@app.get("/")
def read_root():
    return {
        "message": "Moneyminds Chatbot API",
        "usage": "Send a POST request to the /insert_data/ endpoint with a json file to insert data into vector database and /user_query/ for query.",
        "example1": {
            "endpoint": "/insert_data/",
            "method": "POST",
            "file_type": "json",
        },
        "example2": {
            "endpoint": "/user_query/",
        },
        "example3": {
            "endpoint": "/insert_faq/",
            "method": "POST",
            "file_type": "csv",
            "columns": ["FAQ", "Answer"],
        },
        "example4": {
            "endpoint": "/insert_course_excel/",
            "method": "POST",
            "file_type": "xlsx",
            "columns": [
                "campus_name",
                "campus_description",
                "course_name",
                "course_description",
            ],
        },
    }


@app.post("/insert_faq/")
async def insert_faq_data(file: UploadFile = File(...)):
    try:
        content = await file.read()
        faq_data = pd.read_csv(BytesIO(content))

        embeddings = embed.embed_documents(
            [
                "Question:" + question + "\n Answer: " + answer
                for question, answer in zip(faq_data["FAQ"], faq_data["Answer"])
            ]
        )

        for i, row in faq_data.iterrows():
            question = row["FAQ"]
            answer = row["Answer"]

            faq_index.upsert(
                [
                    {
                        "id": f"faq-{i}",
                        "values": embeddings[i],
                        "metadata": {
                            "question": question,
                            "answer": answer,
                            "text": "Question:" + question + "\n Answer: " + answer,
                        },
                    }
                ],
                namespace=FAQ_NAMESPACE,
            )

        k = faq_data.shape[0]
        enhanced_qa_pairs = []

        for answer in faq_data["Answer"]:
            enhanced_qa_pairs.extend(
                paraphrase_questions(generate_question_answer_pairs(answer))
            )

        enhanced_embeddings = embed.embed_documents(
            [
                "Question:" + obj["question"] + "\n Answer: " + obj["answer"]
                for obj in enhanced_qa_pairs
            ]
        )

        for idx, obj in enumerate(enhanced_qa_pairs):
            faq_index.upsert(
                [
                    {
                        "id": f"faq-{k + idx}",
                        "values": enhanced_embeddings[idx],
                        "metadata": {
                            "question": obj["question"],
                            "answer": obj["answer"],
                            "text": "Question:"
                            + obj["question"]
                            + "\n Answer: "
                            + obj["answer"],
                        },
                    }
                ],
                namespace=FAQ_NAMESPACE,
            )

        return "Data inserted!"
    except Exception as e:
        raise HTTPException(status_code=500, detail=f"Error processing data: {str(e)}")


@app.post("/insert_data/")
async def insert_course_data(file: UploadFile = File(...)):
    try:
        contents = await file.read()
        data = json.loads(contents)
        data_rows = [
            {
                "campus": campus["title"],
                "campus_id": campus["_id"],
                "campus_description": campus["description"],
                "course": course["title"],
                "course_id": course["_id"],
                "course_description": course["description"],
                "module": module["title"],
                "module_id": module["_id"],
                "module_description": module["description"],
                "lesson": lesson["title"],
                "lesson_id": lesson["_id"],
                "lesson_description": lesson["description"],
            }
            for campus in data["content"]
            for course in campus["courses"]
            for module in course["modules"]
            for lesson in module["lessons"]
        ]

        df = pd.DataFrame(data_rows)

        grouped_courses = (
            df.groupby("campus_id")["course"]
            .apply(lambda x: ", ".join(list(set(x))))
            .reset_index()
        )
        for description in range(len(df["campus_description"])):
            campus_value = df.loc[description, "campus_id"]
            course_list = grouped_courses[grouped_courses["campus_id"] == campus_value][
                "course"
            ].values[0]
            df.loc[description, "campus_description"] += (
                ". Courses available in this campus are " + course_list
            )

        grouped_modules = (
            df.groupby("course_id")["module"]
            .apply(lambda x: ", ".join(list(set(x))))
            .reset_index()
        )
        for description in range(len(df["course_description"])):
            course_value = df.loc[description, "course_id"]
            module_list = grouped_modules[grouped_modules["course_id"] == course_value][
                "module"
            ].values[0]
            df.loc[description, "course_description"] += (
                ". Modules available in this course are " + module_list
            )
        grouped_lessons = (
            df.groupby("module_id")["lesson"]
            .apply(lambda x: ", ".join(list(set(x))))
            .reset_index()
        )
        for description in range(len(df["module_description"])):
            module_value = df.loc[description, "module_id"]
            lesson_list = grouped_lessons[grouped_lessons["module_id"] == module_value][
                "lesson"
            ].values[0]
            df.loc[description, "module_description"] += (
                ". Lessons available in this module are " + lesson_list
            )
        grouped_lessons = (
            df.groupby("module_id")
            .apply(
                lambda x: "\n".join(
                    f"lesson:{row['lesson']}\n description: {row['lesson_description']} "
                    for _, row in x.iterrows()
                )
            )
            .reset_index(name="lessons_details")
        )
        df = df.drop_duplicates(subset=["module_id"]).merge(
            grouped_lessons, on="module_id"
        )
        df = df.drop(
            [
                "lesson",
                "lesson_description",
                "campus_id",
                "course_id",
                "module_id",
                "lesson_id",
            ],
            axis=1,
        )

        batch_size = 100
        ids = [f"course_id_{i}" for i in range(len(df))]
        cols = list(df.columns)
        for i in range(0, len(df), batch_size):
            i_end = min(len(df), i + batch_size)
            batch = df.iloc[i:i_end].copy()
            batch["text"] = batch.apply(
                lambda row: " ".join([f"{col}: {row[col]}\n" for col in cols]), axis=1
            )

            metadatas = batch.to_dict(orient="records")

            documents = batch["text"].tolist()
            embeds = embed.embed_documents(documents)

            Knowledge_index.upsert(
                vectors=list(zip(ids[i:i_end], embeds, metadatas)),
                namespace=KNOWLEDGE_NAMESPACE,
            )
        all_campuses = ", ".join([campus["title"] for campus in data["content"]])
        campus_overview = f"Overview of campuses. \n The following campuses are available: {all_campuses}"
        Knowledge_index.upsert(
            [
                {
                    "id": f"course_id_{len(df)}",
                    "values": embed.embed_query(campus_overview),
                    "metadata": {
                        "overview": campus_overview,
                        "text": campus_overview,
                    },
                }
            ],
            namespace=KNOWLEDGE_NAMESPACE,
        )
        return {"status": "Data inserted successfully!"}

    except Exception as e:
        raise HTTPException(status_code=500, detail=f"Error processing data: {str(e)}")


@app.post("/insert_course_excel/")
async def insert_course_excel(file: UploadFile = File(...)):
    """Ingest the course sheet (one row per course): campus_name, campus_description, course_name, course_description.
    Produces the same records as the original chatbot-knowledge-base index."""
    try:
        contents = await file.read()
        df = pd.read_excel(BytesIO(contents))
        cols = [
            "campus_name",
            "campus_description",
            "course_name",
            "course_description",
        ]
        missing = [c for c in cols if c not in df.columns]
        if missing:
            raise HTTPException(status_code=400, detail=f"Missing columns: {missing}")
        df = (
            df[cols]
            .fillna("")
            .astype(str)
            .apply(lambda col: col.str.strip())
            .reset_index(drop=True)
        )

        course_lists = df.groupby("campus_name", sort=False)["course_name"].apply(
            lambda x: ", ".join(x)
        )
        df["campus_description"] = df.apply(
            lambda row: (
                row["campus_description"]
                + " Courses avaliable in this campus are "
                + course_lists[row["campus_name"]]
            ),
            axis=1,
        )
        df["text"] = df.apply(lambda row: " ".join(row[c] for c in cols), axis=1)

        batch_size = 96
        ids = [f"course_id_{i}" for i in range(len(df))]
        for i in range(0, len(df), batch_size):
            batch = df.iloc[i : i + batch_size]
            metadatas = batch.to_dict(orient="records")
            embeds = embed.embed_documents(batch["text"].tolist())
            Knowledge_index.upsert(
                vectors=list(zip(ids[i : i + batch_size], embeds, metadatas)),
                namespace=KNOWLEDGE_NAMESPACE,
            )

        all_campuses = ", ".join(df["campus_name"].unique())
        campus_overview = f"Overview of campuses. \n The following campuses are available: {all_campuses}"
        Knowledge_index.upsert(
            [
                {
                    "id": f"course_id_{len(df)}",
                    "values": embed.embed_query(campus_overview),
                    "metadata": {"overview": campus_overview, "text": campus_overview},
                }
            ],
            namespace=KNOWLEDGE_NAMESPACE,
        )
        return {"status": "Data inserted successfully!", "courses": len(df)}
    except HTTPException:
        raise
    except Exception as e:
        raise HTTPException(status_code=500, detail=f"Error processing data: {str(e)}")


async def stream_agent_response(content: str):
    try:
        buffer = ""
        for chunk in agent.run(content):
            buffer += chunk
            while " " in buffer:
                word, buffer = buffer.split(" ", 1)
                yield word + " "
                await asyncio.sleep(0.1)
        if buffer:
            yield buffer
    except Exception as e:
        raise HTTPException(status_code=500, detail=f"Error in streaming: {str(e)}")


@app.websocket("/user_query")
async def websocket_endpoint(websocket: WebSocket):
    await websocket.accept()
    try:
        while True:
            data = await websocket.receive_text()
            async for response_chunk in stream_agent_response(data):
                await websocket.send_text(response_chunk)
    except WebSocketDisconnect as e:
        await websocket.close()
        raise HTTPException(
            status_code=500, detail=f"Web socket disconnected: {str(e)}"
        )
    except Exception as e:
        raise HTTPException(status_code=500, detail=f"Error processing data: {str(e)}")


if __name__ == "__main__":
    import uvicorn

    uvicorn.run(app, host="0.0.0.0", port=8000)
