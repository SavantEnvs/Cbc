# syntax=docker/dockerfile:1.7
#
# Commit image for Cbc (coin-or branch-and-cut MILP solver).
#   DOCKER_BUILDKIT=1 docker build -f mayhem/Dockerfile --build-arg COMMIT=$(git rev-parse HEAD) -t cbc .
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

USER root
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && apt-get install -yq --no-install-recommends \
        pkg-config zlib1g-dev libbz2-dev make curl ca-certificates \
 && rm -rf /var/lib/apt/lists/*

# Cbc's build needs CoinUtils, Osi, Clp and Cgl (upstream's .coin-or/Dependencies, all `master`).
# Each is fetched once from a pinned commit + sha256 into /opt/toolchains/deps/<name>-<sha7>/src and
# built there UNinstrumented (static, -gdwarf-3) for the test/oracle build. mayhem/build.sh rebuilds
# the same sources with the fuzz flags under /mayhem/mayhem/build/ (the MPS/LP readers live in
# CoinUtils, the LP solver in Clp, cut generators in Cgl, so they are part of the fuzzed code).
ARG COINUTILS_SHA=ef607553c38919c3b8e9439a2d814ed463425f06
ARG COINUTILS_SHA256=6082b16526d467610c034be63a23dc080fd7d147302199783f1e09e02d0e2cdc
ARG OSI_SHA=210d8075c8189d5983054e7872e32cbfaa749ccb
ARG OSI_SHA256=19326e85e58d6e9f0683236b30378636db33fa8e8bf4f2732d650e9c6d864458
ARG CLP_SHA=aab2465148558094f5e9f2985a272d947152425f
ARG CLP_SHA256=8bd80eef2da99e73fa23ecb846f22df48673839594fa2bb5a1430afa18bfa444
ARG CGL_SHA=543fa001e595488a30d72d330433e6107c716225
ARG CGL_SHA256=c4f44c5f489bbbb214ba3aa46242365f91c9cc51d50352ff14fd4dc5ad16b3e3
RUN set -eux; pc=""; \
    for spec in "CoinUtils ${COINUTILS_SHA} ${COINUTILS_SHA256}" "Osi ${OSI_SHA} ${OSI_SHA256}" \
                "Clp ${CLP_SHA} ${CLP_SHA256}" "Cgl ${CGL_SHA} ${CGL_SHA256}"; do \
      set -- $spec; n=$1; sha=$2; sum=$3; d=/opt/toolchains/deps/$n-$(echo $sha | cut -c1-7); \
      mkdir -p "$d/src" /tmp/dep-build; \
      curl -fsSL -o /tmp/dep.tgz https://github.com/coin-or/$n/archive/$sha.tar.gz; \
      echo "$sum  /tmp/dep.tgz" | sha256sum -c -; \
      tar -xzf /tmp/dep.tgz --strip-components=1 -C "$d/src"; rm -f /tmp/dep.tgz; \
      cd /tmp/dep-build; \
      PKG_CONFIG_PATH="$pc" "$d/src/configure" --prefix="$d" --disable-shared --enable-static \
          --without-lapack --without-blas --disable-readline \
          CC=clang CXX=clang++ CFLAGS="-O2 -g -gdwarf-3" CXXFLAGS="-O2 -g -gdwarf-3"; \
      make -j"$(nproc)" install; \
      cd /; rm -rf /tmp/dep-build; pc="$d/lib/pkgconfig${pc:+:$pc}"; \
      chmod -R a+rX,go-w "$d"; \
    done

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh — repo ships no functional tests"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
