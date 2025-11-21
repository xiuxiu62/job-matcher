#include "resume_matcher.hpp"
#include <iomanip>
#include <iostream>

int main() {
    std::cout << "=== Resume to Job Matching System ===" << std::endl << std::endl;

    // Create the matching engine
    runtime runtime;

    // Add some sample resumes
    std::cout << "Loading resumes..." << std::endl;

    runtime.add_resume("resume_001",
                       "John Smith - Software Engineer with 5 years of experience in C++ and Python. "
                       "Strong background in backend development, API design, and database optimization. "
                       "Experience with PostgreSQL, Redis, and AWS services. Built scalable microservices "
                       "handling millions of requests. Proficient in Docker and Kubernetes.");

    runtime.add_resume("resume_002",
                       "Sarah Johnson - Frontend Developer specializing in React and TypeScript. "
                       "3 years of experience building responsive web applications. Skilled in modern "
                       "JavaScript frameworks, CSS, HTML5, and UI/UX design. Experience with Redux, "
                       "Next.js, and component-based architecture. Strong focus on accessibility and performance.");

    runtime.add_resume("resume_003",
                       "Michael Chen - Data Scientist with expertise in machine learning and statistical analysis. "
                       "PhD in Computer Science. Proficient in Python, R, TensorFlow, and PyTorch. "
                       "Experience building predictive models, natural language processing systems, and "
                       "recommendation engines. Strong background in deep learning and neural networks.");

    runtime.add_resume("resume_004",
                       "Emily Davis - Full Stack Engineer with 4 years experience. Skilled in both frontend "
                       "and backend technologies including React, Node.js, Python, and SQL databases. "
                       "Built e-commerce platforms and content management systems. Experience with CI/CD, "
                       "AWS, and agile development practices.");

    std::cout << "Loaded 4 resumes." << std::endl << std::endl;

    // Add some sample job postings
    std::cout << "Loading job postings..." << std::endl;

    runtime.add_job("job_001", "Senior Backend Engineer - We are seeking an experienced backend engineer with "
                               "strong C++ or Go programming skills. Must have experience with distributed systems, "
                               "microservices architecture, and cloud platforms like AWS or GCP. Knowledge of "
                               "database optimization and API design is essential. Experience with Docker and "
                               "Kubernetes preferred.");

    runtime.add_job("job_002", "Machine Learning Engineer - Join our AI team to build cutting-edge ML models. "
                               "Requirements include strong Python skills, experience with TensorFlow or PyTorch, "
                               "and deep understanding of neural networks and deep learning. PhD in Computer Science "
                               "or related field preferred. Experience with NLP and recommendation systems is a plus.");

    runtime.add_job("job_003", "Frontend Developer - Looking for a React expert to build modern web applications. "
                               "Must be proficient in JavaScript/TypeScript, React, and state management solutions. "
                               "Experience with responsive design, accessibility standards, and modern CSS frameworks. "
                               "Knowledge of Next.js and component libraries is a bonus.");

    std::cout << "Loaded 3 job postings." << std::endl << std::endl;

    // Train the model
    std::cout << "Training TF-IDF model..." << std::endl;
    runtime.train();
    std::cout << "Training complete!" << std::endl << std::endl;

    // Match each job to resumes
    std::cout << "========================================" << std::endl;
    std::cout << "MATCHING RESULTS" << std::endl;
    std::cout << "========================================" << std::endl << std::endl;

    std::vector<std::string> job_ids = {"job_001", "job_002", "job_003"};
    std::vector<std::string> job_titles = {"Senior Backend Engineer", "Machine Learning Engineer",
                                           "Frontend Developer"};

    for (size_t i = 0; i < job_ids.size(); i++) {
        std::cout << "Job: " << job_titles[i] << " (" << job_ids[i] << ")" << std::endl;
        std::cout << "Top 3 matching candidates:" << std::endl;

        auto matches = runtime.search_resumes_by_job(job_ids[i], 3);

        for (size_t j = 0; j < matches.size(); j++) {
            std::cout << "  " << (j + 1) << ". " << matches[j].resume << " - Similarity: " << std::fixed
                      << std::setprecision(4) << matches[j].similarity_score << std::endl;
        }
        std::cout << std::endl;
    }

    // Example: Find best jobs for a specific candidate
    std::cout << "========================================" << std::endl;
    std::cout << "Finding best jobs for resume_001 (John Smith - C++ Backend Engineer)" << std::endl;
    std::cout << "========================================" << std::endl;

    auto candidate_matches = runtime.search_jobs_by_resume("resume_001", 3);
    for (size_t i = 0; i < candidate_matches.size(); i++) {
        std::cout << "  " << (i + 1) << ". " << candidate_matches[i].job << " - Similarity: " << std::fixed
                  << std::setprecision(4) << candidate_matches[i].similarity_score << std::endl;
    }
    std::cout << std::endl;

    // Show all matches above a threshold
    std::cout << "========================================" << std::endl;
    std::cout << "All matches with similarity > 0.30" << std::endl;
    std::cout << "========================================" << std::endl;

    auto all_matches = runtime.get_all_matches(0.30);
    for (const auto &match : all_matches) {
        std::cout << match.job << " <-> " << match.resume << " : " << std::fixed << std::setprecision(4)
                  << match.similarity_score << std::endl;
    }

    return 0;
}
