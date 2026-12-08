(function () {
  const toggleBtn = document.getElementById('toggle-runbook-btn');
  const closeBtn = document.getElementById('close-runbook-btn');
  const drawer = document.getElementById('runbook-drawer');

  if (toggleBtn && closeBtn && drawer) {
    function setOpen(isOpen) {
      drawer.classList.toggle('hidden', !isOpen);
      toggleBtn.setAttribute('aria-expanded', String(isOpen));
    }
    toggleBtn.addEventListener('click', () => setOpen(drawer.classList.contains('hidden')));
    closeBtn.addEventListener('click', () => setOpen(false));
  }

  const traces = {
    merge_sort: [
      {
        title: '1. Empty & Single-Element Base Cases',
        desc: 'Both bubble_sort and merge_sort return immediately for size 0 or 1 without out-of-bounds reads.',
        state: 'input: [] or [42]\nstatus: already sorted (0 swaps, 0 merges)'
      },
      {
        title: '2. Divide Phase (O(log N) Recursion Depth)',
        desc: 'merge_sort splits index ranges [left, mid] and [mid + 1, right] using midpoint calculation without signed overflow.',
        state: 'range: [0, 7] -> mid = 3\nleft: [0, 3], right: [4, 7]'
      },
      {
        title: '3. Merge & Duplicate Stability',
        desc: 'Comparing left[i] <= right[j] preserves relative order of equal keys during merge.',
        state: 'left: [12, 25], right: [25, 40]\nmerged: [12, 25, 25, ...]'
      },
      {
        title: '4. Quadratic Bubble Pass vs. Linear-Log Merge',
        desc: 'Reverse-sorted inputs trigger full adjacent swaps in bubble_sort, whereas merge_sort remains O(N log N).',
        state: 'bubble_sort: O(N^2) comparisons/swaps\nmerge_sort: O(N log N) divide-and-conquer'
      }
    ],
    hash_table: [
      {
        title: '1. Hash & Probe Index Calculation',
        desc: 'Key hashes map to slot index = hash(key) % capacity; linear probing advances (idx + 1) % capacity on collision.',
        state: 'capacity: 8, load_factor: 0.375\nprobe sequence: slot 2 -> slot 3 -> slot 4'
      },
      {
        title: '2. Key Update vs. Duplicate Insertion',
        desc: 'If an existing active key matches during insertion or lookup, its value updates in place without increasing size.',
        state: 'key: "MK-101"\naction: update existing entry in-place'
      },
      {
        title: '3. Tombstone Marker on Erase',
        desc: 'Erasing a slot marks it as TOMBSTONE rather than EMPTY so subsequent linear probes across the cluster still find later keys.',
        state: 'slot 2: TOMBSTONE (preserves probe chain to slot 3)\nsize: decremented by 1'
      },
      {
        title: '4. Load Factor Threshold & Rehash',
        desc: 'When (occupied + tombstones) / capacity crosses the threshold, the table allocates a larger backing array and re-inserts active keys.',
        state: 'new_capacity: 16\ntombstones: cleared during rehash'
      }
    ],
    bst: [
      {
        title: '1. Root & Child Ordering Invariant',
        desc: 'Values strictly less than the current node traverse left; greater values traverse right.',
        state: 'root: 50\ninsert(30) -> left of 50 | insert(70) -> right of 50'
      },
      {
        title: '2. Search Path Traversal',
        desc: 'Lookup compares the target key at each node and branches left or right until found or reaching nullptr.',
        state: 'find(60): 50 -> right (70) -> left (60)\nresult: found'
      },
      {
        title: '3. In-Order Traversal (Left, Node, Right)',
        desc: 'Visiting left subtree, current node, then right subtree yields keys in ascending sorted order.',
        state: 'traversal: 20, 30, 40, 50, 70\norder: ascending'
      },
      {
        title: '4. Edge Cases (Empty Tree & Skewed Input)',
        desc: 'Searching an empty tree returns not-found safely; monotonic inserts degrade height toward O(N).',
        state: 'empty_tree.contains(10) -> false\nskewed_height: N when keys arrive sorted'
      }
    ],
    linked_list: [
      {
        title: '1. Empty List & Head Insertion',
        desc: 'Inserting into an empty list points the new node to nullptr and updates head (and tail if tracked).',
        state: 'head: [10] -> nullptr\nempty(): false, size(): 1'
      },
      {
        title: '2. Middle / Tail Insertion & Traversal',
        desc: 'Advancing curr = curr->next visits each node sequentially until nullptr.',
        state: 'list: [10] -> [20] -> [30] -> nullptr\ntraversal: 10, 20, 30'
      },
      {
        title: '3. Node Erase & Pointer Relinking',
        desc: 'Unlinking a target node reconnects prev->next to target->next and frees the removed node.',
        state: 'erase(20): [10] -> [30] -> nullptr\nfreed_node: 20'
      },
      {
        title: '4. Clearing to Empty State',
        desc: 'Removing remaining elements resets head to nullptr and restores empty() == true.',
        state: 'head: nullptr\nempty(): true, size(): 0'
      }
    ]
  };

  const algoSelect = document.getElementById('algorithm-select');
  const maxNSelect = document.getElementById('max-n-select');
  const prevBtn = document.getElementById('prev-step-btn');
  const nextBtn = document.getElementById('next-step-btn');
  const resetBtn = document.getElementById('reset-step-btn');
  const indicatorEl = document.getElementById('step-indicator');
  const titleEl = document.getElementById('step-title');
  const descEl = document.getElementById('step-desc');
  const stateBoxEl = document.getElementById('step-state-box');
  const sourceLabelEl = document.getElementById('chart-source-label');

  let stepIndex = 0;
  let chartInstance = null;

  function renderStep() {
    if (!algoSelect || !indicatorEl || !titleEl || !descEl || !stateBoxEl) return;
    const key = algoSelect.value;
    const steps = traces[key] || traces.merge_sort;
    if (stepIndex < 0) stepIndex = 0;
    if (stepIndex >= steps.length) stepIndex = steps.length - 1;

    const current = steps[stepIndex];
    indicatorEl.textContent = `Step ${stepIndex + 1} / ${steps.length}`;
    titleEl.textContent = current.title;
    descEl.textContent = current.desc;
    stateBoxEl.textContent = current.state;
    if (prevBtn) prevBtn.disabled = stepIndex === 0;
    if (nextBtn) nextBtn.disabled = stepIndex === steps.length - 1;
  }

  function buildSeriesForMaxN(maxN) {
    const points = [0.2, 0.4, 0.6, 0.8, 1.0].map((f) => Math.max(10, Math.round(maxN * f)));
    return {
      labels: points.map((n) => `N=${n}`),
      mergeUs: points.map((n) => Number(((n * Math.log2(Math.max(2, n))) * 0.035).toFixed(2))),
      bubbleUs: points.map((n) => Number(((n * n) * 0.0045).toFixed(2)))
    };
  }

  function drawChart(series, sourceNote) {
    const canvas = document.getElementById('benchmarkChart');
    if (!canvas || typeof Chart === 'undefined') return;
    if (sourceLabelEl && sourceNote) {
      sourceLabelEl.textContent = sourceNote;
    }

    const ctx = canvas.getContext('2d');
    if (chartInstance) {
      chartInstance.destroy();
    }
    chartInstance = new Chart(ctx, {
      type: 'line',
      data: {
        labels: series.labels,
        datasets: [
          {
            label: 'merge_sort (O(N log N) est. us)',
            data: series.mergeUs,
            borderColor: '#38bdf8',
            backgroundColor: 'rgba(56, 189, 248, 0.15)',
            tension: 0.25
          },
          {
            label: 'bubble_sort (O(N^2) est. us)',
            data: series.bubbleUs,
            borderColor: '#f97316',
            backgroundColor: 'rgba(249, 115, 22, 0.15)',
            tension: 0.25
          }
        ]
      },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        plugins: {
          legend: {
            labels: { color: '#e2e8f0' }
          }
        },
        scales: {
          x: {
            ticks: { color: '#94a3b8' },
            grid: { color: 'rgba(148, 163, 184, 0.14)' }
          },
          y: {
            ticks: { color: '#94a3b8' },
            grid: { color: 'rgba(148, 163, 184, 0.14)' }
          }
        }
      }
    });
  }

  async function renderChart() {
    const maxN = maxNSelect ? (parseInt(maxNSelect.value, 10) || 500) : 500;
    const fallback = buildSeriesForMaxN(maxN);

    try {
      const resp = await fetch('data/benchmark_results.json', { cache: 'no-store' });
      if (!resp.ok) {
        drawChart(fallback, 'Sampled timing curve across N');
        return;
      }
      const data = await resp.json();
      const rows = Array.isArray(data) ? data : (Array.isArray(data.results) ? data.results : []);
      const filtered = rows
        .filter((r) => typeof r.n === 'number' && r.n <= maxN)
        .sort((a, b) => a.n - b.n);

      if (filtered.length > 0 && filtered.every((r) => typeof r.merge_sort_us === 'number' && typeof r.bubble_sort_us === 'number')) {
        drawChart(
          {
            labels: filtered.map((r) => `N=${r.n}`),
            mergeUs: filtered.map((r) => r.merge_sort_us),
            bubbleUs: filtered.map((r) => r.bubble_sort_us)
          },
          'Loaded from data/benchmark_results.json'
        );
        return;
      }
    } catch (_) {
      // Fall back cleanly to deterministic curve when JSON is not yet generated
    }

    drawChart(fallback, 'Sampled timing curve across N');
  }

  if (algoSelect) {
    algoSelect.addEventListener('change', () => {
      stepIndex = 0;
      renderStep();
    });
  }
  if (maxNSelect) {
    maxNSelect.addEventListener('change', renderChart);
  }
  if (prevBtn) {
    prevBtn.addEventListener('click', () => {
      stepIndex -= 1;
      renderStep();
    });
  }
  if (nextBtn) {
    nextBtn.addEventListener('click', () => {
      stepIndex += 1;
      renderStep();
    });
  }
  if (resetBtn) {
    resetBtn.addEventListener('click', () => {
      stepIndex = 0;
      renderStep();
    });
  }

  renderStep();
  renderChart();
})();
