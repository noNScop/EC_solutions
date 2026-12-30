CXX      ?= c++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pedantic

COMMON_SRC = common/instance.cpp common/solution.cpp
COMMON_HDR = common/instance.hpp common/solution.hpp

.PHONY: all task_1 run_task_1 plot_task_1 task_2 run_task_2 plot_task_2 task_3 run_task_3 plot_task_3 task_4 run_task_4 plot_task_4 task_5 run_task_5 plot_task_5 task_6 run_task_6 plot_task_6 task_7 run_task_7 plot_task_7 clean

all: task_1 task_2 task_3 task_4 task_5 task_6 task_7

task_1: build/task_1

build/task_1: task_1/main.cpp task_1/heuristics.cpp task_1/heuristics.hpp $(COMMON_SRC) $(COMMON_HDR)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -o $@ task_1/main.cpp task_1/heuristics.cpp $(COMMON_SRC)

run_task_1: build/task_1
	./build/task_1 results/task_1 data/TSPA.csv data/TSPB.csv

plot_task_1:
	python3 scripts/plot.py results/task_1 data/TSPA.csv data/TSPB.csv

task_2: build/task_2

build/task_2: task_2/main.cpp task_2/regret_heuristics.cpp task_2/regret_heuristics.hpp $(COMMON_SRC) $(COMMON_HDR)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -o $@ task_2/main.cpp task_2/regret_heuristics.cpp $(COMMON_SRC)

run_task_2: build/task_2
	./build/task_2 results/task_2 data/TSPA.csv data/TSPB.csv

plot_task_2:
	python3 scripts/plot.py results/task_2 data/TSPA.csv data/TSPB.csv

task_3: build/task_3

build/task_3: task_3/main.cpp task_3/local_search.cpp task_3/local_search.hpp task_1/heuristics.cpp task_1/heuristics.hpp task_2/regret_heuristics.cpp task_2/regret_heuristics.hpp $(COMMON_SRC) $(COMMON_HDR)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -o $@ task_3/main.cpp task_3/local_search.cpp task_1/heuristics.cpp task_2/regret_heuristics.cpp $(COMMON_SRC)

run_task_3: build/task_3
	./build/task_3 results/task_3 data/TSPA.csv data/TSPB.csv

plot_task_3:
	python3 scripts/plot.py results/task_3 data/TSPA.csv data/TSPB.csv

task_4: build/task_4

build/task_4: task_4/main.cpp task_4/candidate_moves.cpp task_4/candidate_moves.hpp task_3/local_search.cpp task_3/local_search.hpp task_1/heuristics.cpp task_1/heuristics.hpp $(COMMON_SRC) $(COMMON_HDR)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -o $@ task_4/main.cpp task_4/candidate_moves.cpp task_3/local_search.cpp task_1/heuristics.cpp $(COMMON_SRC)

run_task_4: build/task_4
	./build/task_4 results/task_4 data/TSPA.csv data/TSPB.csv

plot_task_4:
	python3 scripts/plot.py results/task_4 data/TSPA.csv data/TSPB.csv

clean:
	rm -rf build

task_5: build/task_5

build/task_5: task_5/main.cpp task_5/move_list.cpp task_5/move_list.hpp task_4/candidate_moves.cpp task_4/candidate_moves.hpp task_3/local_search.cpp task_3/local_search.hpp task_1/heuristics.cpp task_1/heuristics.hpp $(COMMON_SRC) $(COMMON_HDR)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -o $@ task_5/main.cpp task_5/move_list.cpp task_4/candidate_moves.cpp task_3/local_search.cpp task_1/heuristics.cpp $(COMMON_SRC)

run_task_5: build/task_5
	./build/task_5 results/task_5 data/TSPA.csv data/TSPB.csv

plot_task_5:
	python3 scripts/plot.py results/task_5 data/TSPA.csv data/TSPB.csv

TASK_5_LS_SRC = task_5/move_list.cpp task_1/heuristics.cpp $(COMMON_SRC)
TASK_5_LS_HDR = task_5/move_list.hpp task_1/heuristics.hpp $(COMMON_HDR)

task_6: build/task_6

build/task_6: task_6/main.cpp task_6/msls_ils.cpp task_6/msls_ils.hpp task_2/regret_heuristics.cpp task_2/regret_heuristics.hpp $(TASK_5_LS_SRC) $(TASK_5_LS_HDR)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -o $@ task_6/main.cpp task_6/msls_ils.cpp task_2/regret_heuristics.cpp $(TASK_5_LS_SRC)

run_task_6: build/task_6
	./build/task_6 results/task_6 data/TSPA.csv data/TSPB.csv

plot_task_6:
	python3 scripts/plot.py results/task_6 data/TSPA.csv data/TSPB.csv

task_7: build/task_7

build/task_7: task_7/main.cpp task_7/lns.cpp task_7/lns.hpp task_6/msls_ils.cpp task_6/msls_ils.hpp task_2/regret_heuristics.cpp task_2/regret_heuristics.hpp $(TASK_5_LS_SRC) $(TASK_5_LS_HDR)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -o $@ task_7/main.cpp task_7/lns.cpp task_6/msls_ils.cpp task_2/regret_heuristics.cpp $(TASK_5_LS_SRC)

run_task_7: build/task_7
	./build/task_7 results/task_7 data/TSPA.csv data/TSPB.csv

plot_task_7:
	python3 scripts/plot.py results/task_7 data/TSPA.csv data/TSPB.csv
	python3 scripts/plot_trajectory.py results/task_7

# Very good solutions used as the reference in task 8, e.g.
#   make run_task_8 BEST_A=results/task_7/best/TSPA_<method>.txt BEST_B=results/task_7/best/TSPB_<method>.txt
BEST_A ?= results/task_6/best/TSPA_ils_db2_ns4.txt
BEST_B ?= results/task_6/best/TSPB_ils_db2_ns4.txt

task_8: build/task_8

build/task_8: task_8/main.cpp task_8/convexity_tests.cpp task_8/convexity_tests.hpp task_3/local_search.cpp task_3/local_search.hpp task_1/heuristics.cpp task_1/heuristics.hpp $(COMMON_SRC) $(COMMON_HDR)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -o $@ task_8/main.cpp task_8/convexity_tests.cpp task_3/local_search.cpp task_1/heuristics.cpp $(COMMON_SRC)

run_task_8: build/task_8
	@test -f "$(BEST_A)" -a -f "$(BEST_B)" || { echo "Set BEST_A and BEST_B to existing best-solution files (see the comment in the Makefile)"; exit 1; }
	./build/task_8 results/task_8 data/TSPA.csv "$(BEST_A)" data/TSPB.csv "$(BEST_B)"

plot_task_8:
	python3 scripts/plot_correlation.py results/task_8