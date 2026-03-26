PROJECT_ROOT := $(shell pwd)
BACKEND_DIR := $(PROJECT_ROOT)/backend
FRONTEND_DIR := $(PROJECT_ROOT)/frontend
BACKEND_BUILD := $(BACKEND_DIR)/build

.PHONY: backend-configure backend-build backend-test benchmark frontend-install frontend-dev frontend-build dev docker-up docker-down

backend-configure:
	cmake -S $(BACKEND_DIR) -B $(BACKEND_BUILD)

backend-build: backend-configure
	cmake --build $(BACKEND_BUILD) --target orderbook_server orderbook_benchmark

backend-test: backend-configure
	cmake --build $(BACKEND_BUILD) --target orderbook_tests
	ctest --test-dir $(BACKEND_BUILD) --output-on-failure

benchmark: backend-build
	$(BACKEND_BUILD)/orderbook_benchmark 200000

frontend-install:
	cd $(FRONTEND_DIR) && npm install

frontend-dev:
	cd $(FRONTEND_DIR) && npm run dev

frontend-build:
	cd $(FRONTEND_DIR) && npm install && npm run build

dev:
	@echo "Run backend and frontend in separate terminals:"
	@echo "  make backend-build && ./backend/build/orderbook_server"
	@echo "  make frontend-install && make frontend-dev"

docker-up:
	docker compose up --build

docker-down:
	docker compose down
