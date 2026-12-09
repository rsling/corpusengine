# Build the reference container and run the golden API tests against it.
ENGINE ?= podman
IMAGE  ?= corpusengine:full
PORT   ?= 18080
NAME   ?= corpusengine-test
API    := http://127.0.0.1:$(PORT)/bonito/run.cgi

.PHONY: image up down test update-golden

image:
	$(ENGINE) build -f container/Containerfile -t $(IMAGE) .

# The container is started with --rm, so stopping it also discards it and
# every run starts without cached results.
up:
	$(ENGINE) run --rm -d --name $(NAME) -p 127.0.0.1:$(PORT):80 $(IMAGE) >/dev/null
	@for i in $$(seq 30); do \
	    curl -sf -o /dev/null '$(API)/corp_info?corpname=susanne&format=json' && exit 0; sleep 1; \
	done; echo "server did not start" >&2; exit 1

down:
	$(ENGINE) stop -t 2 $(NAME) >/dev/null

test: up
	python3 tests/golden/run.py --base-url $(API); \
	    status=$$?; $(ENGINE) stop -t 2 $(NAME) >/dev/null; exit $$status

update-golden: up
	python3 tests/golden/run.py --base-url $(API) --update; \
	    status=$$?; $(ENGINE) stop -t 2 $(NAME) >/dev/null; exit $$status
