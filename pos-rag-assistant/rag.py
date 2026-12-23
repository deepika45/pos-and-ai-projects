"""Retrieval-augmented assistant for POS troubleshooting (standard library only).

Retrieval is TF-IDF with cosine similarity. If AZURE_OPENAI_URL and
AZURE_OPENAI_KEY are set, an LLM writes the answer from the retrieved text.
Otherwise the retrieved passages are returned as they are.
"""
import json
import math
import os
import re
import sys
import urllib.request
from collections import Counter
from pathlib import Path

STOP = set("a an and are be but do does for if in is it my no not of on or that the to what why".split())


def tokens(text):
    return [w for w in re.findall(r"[a-z0-9]+", text.lower()) if w not in STOP]


def load_chunks(folder):
    chunks = []
    for path in sorted(Path(folder).glob("*.md")):
        for block in path.read_text(encoding="utf-8").split("\n\n"):
            block = block.strip()
            if block.startswith("#"):
                block = "\n".join(block.splitlines()[1:]).strip()
            if block:
                chunks.append((path.name, block))
    return chunks


class Retriever:
    def __init__(self, chunks):
        self.chunks = chunks
        docs = [Counter(tokens(text)) for _, text in chunks]
        df = Counter(word for d in docs for word in d)
        self.idf = {w: math.log((1 + len(docs)) / (1 + n)) + 1 for w, n in df.items()}
        self.vectors = [self._vector(d) for d in docs]

    def _vector(self, counts):
        vec = {w: c * self.idf.get(w, 0) for w, c in counts.items()}
        norm = math.sqrt(sum(v * v for v in vec.values())) or 1
        return {w: v / norm for w, v in vec.items()}

    def search(self, query, k=2, minimum=0.15):
        q = self._vector(Counter(tokens(query)))
        scored = [(sum(q[w] * v.get(w, 0) for w in q), c) for v, c in zip(self.vectors, self.chunks)]
        scored.sort(key=lambda x: x[0], reverse=True)
        return [chunk for score, chunk in scored[:k] if score >= minimum]


def ask_llm(question, context):
    body = {"messages": [
        {"role": "system", "content": "Answer only from the context. If it is not there, say you do not know."},
        {"role": "user", "content": f"Context:\n{context}\n\nQuestion: {question}"},
    ]}
    request = urllib.request.Request(
        os.environ["AZURE_OPENAI_URL"],  # full chat completions URL of your deployment
        data=json.dumps(body).encode(),
        headers={"Content-Type": "application/json", "api-key": os.environ["AZURE_OPENAI_KEY"]},
    )
    with urllib.request.urlopen(request, timeout=30) as response:
        return json.load(response)["choices"][0]["message"]["content"]


def answer(question, retriever):
    hits = retriever.search(question)
    if not hits:
        return "I don't know. Nothing in the manuals matches."
    context = "\n".join(f"[{source}] {text}" for source, text in hits)
    if os.getenv("AZURE_OPENAI_URL") and os.getenv("AZURE_OPENAI_KEY"):
        return ask_llm(question, context)
    return context


if __name__ == "__main__":
    retriever = Retriever(load_chunks(Path(__file__).parent / "manuals"))
    print(answer(" ".join(sys.argv[1:]) or "card payment timed out", retriever))
