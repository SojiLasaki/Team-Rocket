FROM debian:bookworm-slim AS build

RUN apt-get update && apt-get install -y --no-install-recommends g++ nlohmann-json3-dev && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY . .
RUN g++ -std=c++17 orchestrator.cpp pass1/pass1.cpp intermediate/runIntermediate.cpp intermediate/helpers.cpp pass2/pass2.cpp path_helper.cpp -o /usr/local/bin/team-rocket-assembler

FROM debian:bookworm-slim

RUN apt-get update && apt-get install -y --no-install-recommends libstdc++6 && rm -rf /var/lib/apt/lists/*

COPY --from=build /usr/local/bin/team-rocket-assembler /usr/local/bin/team-rocket-assembler
WORKDIR /work
ENTRYPOINT ["/usr/local/bin/team-rocket-assembler"]
