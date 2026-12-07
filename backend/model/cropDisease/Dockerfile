# Use a lightweight Python image
FROM python:3.10-slim

# Set working directory inside the container
WORKDIR /app

# Copy dependency file first (for caching)
COPY requirements.txt .

# CPU-only PyTorch first, so pip does not pull several GB of GPU libraries
RUN pip install --no-cache-dir torch torchvision --index-url https://download.pytorch.org/whl/cpu --extra-index-url https://pypi.org/simple

# Install Python dependencies
RUN pip install --no-cache-dir -r requirements.txt

# Copy all source files (including models and script)
COPY . .

# Expose ML server port
EXPOSE 8001

# Start FastAPI ML server
CMD ["python", "diseasePrediction.py"]
