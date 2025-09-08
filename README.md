# lock-free-queue

This is an implementation of a lock-free queue, which uses a circular bounded queue and atomics in order to handle concurrency.

Initial benchmarking shows that the lock-free queue performs around 2-3x better than a naive implementation with a mutex wrapping a queue.

<img width="633" height="474" alt="image" src="https://github.com/user-attachments/assets/68dbcd9a-10e3-40f8-890a-cc70b336557f" />

<img width="627" height="474" alt="image" src="https://github.com/user-attachments/assets/705fbd7e-c12f-4718-a41c-22d183cb56c1" />


# Instructions

start by running cmake:

```
cmake -S . -B build
cmake --build build
```

then you can run tests from the build directory:
```
cd build
ctest 
```

You can also run the benchmarking script on your own machine:
```
cd build
./benchmark
```

To display results, run from root:
```
python benchmarks/display/display_results.py
```
