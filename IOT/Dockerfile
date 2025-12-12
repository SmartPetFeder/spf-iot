FROM python:3.11-slim

WORKDIR /app

# Install system dependencies
RUN apt-get update && apt-get install -y \
    gcc \
    && rm -rf /var/lib/apt/lists/*

# Copy requirements
COPY requirements.txt .

# Install Python dependencies
RUN pip install --no-cache-dir -r requirements.txt

# Copy test files
COPY tests/ ./tests/

# Create reports directory
RUN mkdir -p /app/reports

# Default command
CMD ["pytest", "tests/comprehensive_petfeeder_tests.py", "-v", "--html=reports/report.html", "--self-contained-html"]