CXXFLAGS += -std=c++17 -O2 -Is3/main -Wno-deprecated-declarations
.PHONY: test gallery
test:
	mkdir -p shots
	$(CXX) $(CXXFLAGS) tests/answer_test.cpp s3/main/halo_draw.cpp -o shots/answer_test
	./shots/answer_test
gallery:
	mkdir -p shots docs/screens
	$(CXX) $(CXXFLAGS) tests/gallery.cpp s3/main/halo_draw.cpp -o shots/gallery
	./shots/gallery
	python3 tests/render.py
