#pragma once

#include "defines.hpp"
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

using id = std::string;
using tf_idf_vector = std::unordered_map<std::string, f64>;

struct document {
    ::id id;
    const char *raw_text;
    std::vector<std::string> tokens;
    tf_idf_vector term_frequencies;
};

struct match {
    id resume;
    id job;
    f64 similarity_score;

    bool operator<(const match &other) const;
};

struct text_preprocessor {
    std::set<std::string> stopwords;

    void init();
    void deinit();

    std::vector<std::string> tokenize(const std::string &str) const;
    document preprocess_document(id id, const char *text) const;

  private:
    bool is_valid_token(const std::string &token) const;
};

// TF-IDF calculator
struct tf_idf_calculator {
    std::unordered_map<std::string, u32> document_frequency; // How many docs contain each term
    u32 total_documents = 0;

    void init();
    void deinit();

    // Build IDF values from a collection of documents
    void fit(const std::vector<document> &documents);

    // Convert a document to TF-IDF vector
    tf_idf_vector transform(const document &doc) const;

    f64 get_idf(const std::string &term) const;
};

struct runtime {
    text_preprocessor preprocessor;
    tf_idf_calculator calculator;

    struct {
        std::vector<document> resumes, jobs;
        std::vector<tf_idf_vector> resume_vectors, job_vectors;
    } database;

    void init();
    void deinit();

    void add_resume(id id, const std::string &text);
    void add_job(id id, const std::string &text);

    void train();

    std::vector<match> search_resumes_by_job(id job, i32 top_k = 5);
    std::vector<match> search_jobs_by_resume(id resume, i32 top_k = 5);
    std::vector<match> get_all_matches(f64 threshold = 0.0);
};

f64 cosine_similarity(const tf_idf_vector &vec1, const tf_idf_vector &vec2);
f64 tf_idf_vector_magnitude(const tf_idf_vector &vec);
