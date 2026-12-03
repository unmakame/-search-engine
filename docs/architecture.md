# Architecture notes

The project uses a simple inverted-index model:

1. All text files in the target directory are scanned.
2. Each file is tokenized and normalized to lowercase.
3. A word-to-document frequency map is built.
4. Search queries are processed the same way and scored by BM25 (k1 = 1.2, b = 0.75).

This approach is easy to understand and works well for small and medium text corpora.
