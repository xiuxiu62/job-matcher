#include "resume_matcher.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>

static const std::string common_stopwords[] = {
    "a",   "an",   "and",  "are", "as",   "at",   "be",    "by",  "for",   "from", "has",  "he",  "in",
    "is",  "it",   "its",  "of",  "on",   "that", "the",   "to",  "was",   "will", "with", "the", "this",
    "but", "they", "have", "had", "what", "when", "where", "who", "which", "why",  "how",
};

static std::string to_lowercase(const std::string &str);

bool match::operator<(const match &other) const {
    return similarity_score > other.similarity_score;
}

//////////////////////
// Text Preprocessor
//

void text_preprocessor::init() {
    stopwords = std::set<std::string>();
    for (const std::string &word : common_stopwords) {
        stopwords.insert(word);
    }
}

void text_preprocessor::deinit() {
    return;
}

bool text_preprocessor::is_valid_token(const std::string &token) const {
    if (token.empty() || token.length() < 2 || stopwords.count(token) > 0) {
        return false;
    }

    // Token should contain at least one letter
    bool has_letter = false;
    for (char c : token) {
        if (std::isalpha(c)) {
            has_letter = true;
            break;
        }
    }
    return has_letter;
}

std::vector<std::string> text_preprocessor::tokenize(const std::string &text) const {
    std::vector<std::string> tokens;
    std::string current_token;

    for (char c : text) {
        if (std::isalnum(c)) {
            current_token += c;
        } else {
            if (!current_token.empty()) {
                std::string lower_token = to_lowercase(current_token);
                if (is_valid_token(lower_token)) {
                    tokens.push_back(lower_token);
                }
                current_token.clear();
            }
        }
    }

    // Final token
    if (!current_token.empty()) {
        std::string lower_token = to_lowercase(current_token);
        if (is_valid_token(lower_token)) {
            tokens.push_back(lower_token);
        }
    }

    return tokens;
}

document text_preprocessor::preprocess_document(id id, const char *text) const {
    document doc;
    doc.id = id;
    doc.raw_text = text;
    doc.tokens = tokenize(text);

    // Calculate term frequencies (TF)
    std::unordered_map<std::string, u32> term_counts;
    for (const auto &token : doc.tokens) {
        term_counts[token]++;
    }

    // Normalize by document length
    u32 total_terms = doc.tokens.size();
    if (total_terms > 0) {
        for (const auto &pair : term_counts) {
            doc.term_frequencies[pair.first] = (f64)pair.second / total_terms;
        }
    }

    return doc;
}

//////////////////////
// TFIDF Calculator
//

void tf_idf_calculator::init() {
    document_frequency = std::unordered_map<std::string, u32>();
    total_documents = 0;
}

void tf_idf_calculator::deinit() {
    return;
}

void tf_idf_calculator::fit(const std::vector<document> &documents) {
    total_documents = documents.size();
    document_frequency.clear();

    for (const auto &doc : documents) {
        std::set<std::string> unique_terms;

        for (const auto &token : doc.tokens) {
            unique_terms.insert(token);
        }

        for (const auto &term : unique_terms) {
            document_frequency[term]++;
        }
    }
}

tf_idf_vector tf_idf_calculator::transform(const document &doc) const {
    tf_idf_vector vec;

    for (const auto &pair : doc.term_frequencies) {
        const std::string &term = pair.first;
        f64 tf = pair.second;
        f64 idf = get_idf(term);
        vec[term] = tf * idf;
    }

    return vec;
}

f64 tf_idf_calculator::get_idf(const std::string &term) const {
    auto it = document_frequency.find(term);
    if (it == document_frequency.end()) {
        return 0.0;
    }

    // IDF = log(total_docs / docs_with_term)
    // Add 1 to avoid division by zero and smooth the values
    return std::log((f64)(total_documents + 1) / (it->second + 1));
}

//////////////////////
// Runtime
//

void runtime::init() {
    return;
}

void runtime::deinit() {
    return;
}

void runtime::add_resume(id id, const std::string &text) {
    database.resumes.push_back(preprocessor.preprocess_document(id, text.c_str()));
}

void runtime::add_job(id id, const std::string &text) {
    database.jobs.push_back(preprocessor.preprocess_document(id, text.c_str()));
}

void runtime::train() {
    // Combine all documents for IDF calculation
    std::vector<document> all_docs;
    all_docs.insert(all_docs.end(), database.resumes.begin(), database.resumes.end());
    all_docs.insert(all_docs.end(), database.jobs.begin(), database.jobs.end());

    // Build IDF model
    calculator.fit(all_docs);

    // Transform all documents to TF-IDF vectors
    database.resume_vectors.clear();
    for (const auto &resume : database.resumes) {
        database.resume_vectors.push_back(calculator.transform(resume));
    }

    database.job_vectors.clear();
    for (const auto &job : database.jobs) {
        database.job_vectors.push_back(calculator.transform(job));
    }
}

std::vector<match> runtime::search_resumes_by_job(id job, i32 top_k) {
    std::vector<match> matches;

    // Find the job posting
    i32 job_idx = -1;
    for (size_t i = 0; i < database.jobs.size(); i++) {
        if (database.jobs[i].id == job) {
            job_idx = i;
            break;
        }
    }

    if (job_idx == -1) {
        std::cerr << "Job posting not found: " << job << std::endl;
        return matches;
    }

    // Compute similarity with all resumes
    const auto &job_vec = database.job_vectors[job_idx];
    for (size_t i = 0; i < database.resumes.size(); i++) {
        match match;
        match.resume = database.resumes[i].id;
        match.job = job;
        match.similarity_score = cosine_similarity(job_vec, database.resume_vectors[i]);
        matches.push_back(match);
    }

    // Sort by similarity (descending)
    std::sort(matches.begin(), matches.end());

    // Return top K
    if (matches.size() > static_cast<size_t>(top_k)) {
        matches.resize(top_k);
    }

    return matches;
}

std::vector<match> runtime::search_jobs_by_resume(id resume, i32 top_k) {
    std::vector<match> matches;

    // Find the resume
    int resume_idx = -1;
    for (size_t i = 0; i < database.resumes.size(); i++) {
        if (database.resumes[i].id == resume) {
            resume_idx = i;
            break;
        }
    }

    if (resume_idx == -1) {
        std::cerr << "Resume not found: " << resume << std::endl;
        return matches;
    }

    // Compute similarity with all job postings
    const auto &resume_vec = database.resume_vectors[resume_idx];
    for (size_t i = 0; i < database.jobs.size(); i++) {
        match match;
        match.resume = resume;
        match.job = database.jobs[i].id;
        match.similarity_score = cosine_similarity(resume_vec, database.job_vectors[i]);
        matches.push_back(match);
    }

    // Sort by similarity (descending)
    std::sort(matches.begin(), matches.end());

    // Return top K
    if (matches.size() > static_cast<size_t>(top_k)) {
        matches.resize(top_k);
    }

    return matches;
}

std::vector<match> runtime::get_all_matches(f64 threshold) {
    std::vector<match> all_matches;

    for (usize j = 0; j < database.jobs.size(); j++) {
        for (usize r = 0; r < database.resumes.size(); r++) {
            f64 similarity = cosine_similarity(database.job_vectors[j], database.resume_vectors[r]);

            if (similarity >= threshold) {
                match match;
                match.job = database.jobs[j].id;
                match.resume = database.resumes[r].id;
                match.similarity_score = similarity;
                all_matches.push_back(match);
            }
        }
    }

    std::sort(all_matches.begin(), all_matches.end());
    return all_matches;
}

//////////////////////
// Utility
//

f64 cosine_similarity(const tf_idf_vector &vec1, const tf_idf_vector &vec2) {
    // Dot product
    f64 p = 0.0;
    for (const auto &pair : vec1) {
        const std::string &term = pair.first;
        auto it = vec2.find(term);
        if (it != vec2.end()) {
            p += pair.second * it->second;
        }
    }

    f64 m1 = tf_idf_vector_magnitude(vec1);
    f64 m2 = tf_idf_vector_magnitude(vec2);

    if (m1 == 0.0 || m2 == 0.0) {
        return 0.0;
    }

    return p / (m1 * m2);
}

f64 tf_idf_vector_magnitude(const tf_idf_vector &vec) {
    f64 sum = 0.0;
    for (const auto &pair : vec) {
        sum += pair.second * pair.second;
    }
    return std::sqrt(sum);
}

static std::string to_lowercase(const std::string &str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), [](u8 c) { return std::tolower(c); });
    return result;
}
