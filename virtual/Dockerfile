FROM python:3.13-slim
RUN apt-get update && apt-get install -y --no-install-recommends build-essential libsdl2-dev xvfb xdotool imagemagick git \
 && rm -rf /var/lib/apt/lists/*
RUN pip install --no-cache-dir esphome==2026.12.2
COPY run.sh /run.sh
RUN chmod +x /run.sh
WORKDIR /src
ENV DISPLAY=:99
CMD ["/run.sh"]
