#include "myers.hpp"

#include <algorithm>
#include <stack>

namespace {
class Myers {
 private:
  const std::vector<int>& a_;
  const std::vector<int>& b_;
  std::vector<std::pair<int, int>>& out_;
  std::vector<int> v1_, v2_;

  void solve(int al, int ar, int bl, int br) {
    struct Grid {
      int al, ar, bl, br;
      bool emitSuffix;
    };

    std::stack<Grid> st;
    st.push({al, ar, bl, br, false});

    while (!st.empty()) {
      Grid grid = st.top();
      st.pop();

      if (grid.emitSuffix) {
        for (int i = 0; i < grid.ar - grid.al; ++i)
          out_.emplace_back(grid.al + i, grid.bl + i);

        continue;
      }

      while (grid.al < grid.ar && grid.bl < grid.br &&
             a_[grid.al] == b_[grid.bl]) {
        out_.emplace_back(grid.al, grid.bl);
        ++grid.al;
        ++grid.bl;
      }

      int suffix = 0;

      while (grid.ar - suffix > grid.al && grid.br - suffix > grid.bl &&
             a_[grid.ar - suffix - 1] == b_[grid.br - suffix - 1]) {
        ++suffix;
      }

      grid.ar -= suffix;
      grid.br -= suffix;

      if (suffix > 0) {
        st.push({grid.ar, grid.ar + suffix, grid.br, grid.br + suffix, true});
      }

      if (grid.al < grid.ar && grid.bl < grid.br) {
        int x, y;

        if (middleSnake(grid.al, grid.ar, grid.bl, grid.br, x, y)) {
          st.push({grid.al + x, grid.ar, grid.bl + y, grid.br, false});

          st.push({grid.al, grid.al + x, grid.bl, grid.bl + y, false});
        }
      }
    }
  }

  bool middleSnake(int al, int ar, int bl, int br, int& rx, int& ry) {
    const int n = ar - al, m = br - bl;
    const int maxD = (n + m + 1) / 2;
    const int off = maxD;
    const int len = 2 * maxD + 2;

    std::fill(v1_.begin(), v1_.begin() + len, -1);
    std::fill(v2_.begin(), v2_.begin() + len, -1);
    v1_[off + 1] = 0;
    v2_[off + 1] = 0;

    const int delta = n - m;

    const bool front = (delta % 2 != 0);

    int k1start = 0, k1end = 0, k2start = 0, k2end = 0;

    for (int d = 0; d < maxD; ++d) {
      for (int k1 = -d + k1start; k1 <= d - k1end; k1 += 2) {
        int ko = off + k1;
        int x1;
        if (k1 == -d || (k1 != d && v1_[ko - 1] < v1_[ko + 1]))
          x1 = v1_[ko + 1];
        else
          x1 = v1_[ko - 1] + 1;

        int y1 = x1 - k1;

        while (x1 < n && y1 < m && a_[al + x1] == b_[bl + y1]) {
          ++x1;
          ++y1;
        }

        v1_[ko] = x1;

        if (x1 > n)
          k1end += 2;
        else if (y1 > m)
          k1start += 2;

        else if (front) {
          int ko2 = off + delta - k1;
          if (ko2 >= 0 && ko2 < len && v2_[ko2] != -1) {
            int x2 = n - v2_[ko2];
            if (x1 >= x2) {
              rx = x1;
              ry = y1;
              return true;
            }
          }
        }
      }

      for (int k2 = -d + k2start; k2 <= d - k2end; k2 += 2) {
        int ko = off + k2;
        int x2;
        if (k2 == -d || (k2 != d && v2_[ko - 1] < v2_[ko + 1]))
          x2 = v2_[ko + 1];
        else
          x2 = v2_[ko - 1] + 1;

        int y2 = x2 - k2;

        while (x2 < n && y2 < m && a_[ar - x2 - 1] == b_[br - y2 - 1]) {
          ++x2;
          ++y2;
        }

        v2_[ko] = x2;

        if (x2 > n)
          k2end += 2;
        else if (y2 > m)
          k2start += 2;

        else if (!front) {
          int ko1 = off + delta - k2;
          if (ko1 >= 0 && ko1 < len && v1_[ko1] != -1) {
            int x1 = v1_[ko1];
            int y1 = off + x1 - ko1;
            if (x1 >= n - x2) {
              rx = x1;
              ry = y1;
              return true;
            }
          }
        }
      }
    }

    return false;
  }

 public:
  Myers(const std::vector<int>& a, const std::vector<int>& b,
        std::vector<std::pair<int, int>>& out)
      : a_(a),
        b_(b),
        out_(out),
        v1_(a.size() + b.size() + 4),
        v2_(a.size() + b.size() + 4) {}

  void run() { solve(0, (int)a_.size(), 0, (int)b_.size()); }
};
};  // namespace

std::vector<std::pair<int, int>> myersMatches(const std::vector<int>& a,
                                              const std::vector<int>& b) {
  std::vector<std::pair<int, int>> m;
  Myers(a, b, m).run();
  return m;
}