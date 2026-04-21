#pragma once
#include <queue>
#include <string>
#include <unordered_set>
#include <vector>
// You are NOT allowed to add any headers
// without the permission of TAs.
namespace Grammar {
class NFA;
NFA MakeStar(const char &character);
NFA MakePlus(const char &character);
NFA MakeQuestion(const char &character);
NFA Concatenate(const NFA &nfa1, const NFA &nfa2);
NFA Union(const NFA &nfa1, const NFA &nfa2);
NFA MakeSimple(const char &character);
/*!
  \brief This class is used to store the type of the transition.
  \details You can use it like this:
  \code
      TransitionType type = TransitionType::Epsilon;
      TransitionType type2 = TransitionType::a;
      TransitionType type3 = TransitionType::b;
  \endcode
*/
enum class TransitionType { Epsilon, a, b };
struct Transition {
  /*!
    \brief value is used to store which character to match.
  */
  TransitionType type;
  /*!
    \brief This is used to store which node the transition is going to.
  */
  int to;
  Transition(TransitionType type, int to) : type(type), to(to) {}
};
class NFA {
private:
  /*!
    \brief This is used to store the start state of the NFA.
  */
  int start;
  /*!
    \brief This is used to store the end state of the NFA.
  */
  std::unordered_set<int> ends;
  /*!
    \brief This is used to store the transitions of the NFA.
    \details For example, transitions[3] stores all the transitions beginning
    with \n    \details state 3.
  */
  std::vector<std::vector<Transition>> transitions;

public:
  NFA() = default;
  ~NFA() = default;
  /*!
    \brief Get the epsilon closure of a state.
    \param state The state to get the epsilon closure of.
    \return The epsilon closure of the state.
*/
  std::unordered_set<int>
  GetEpsilonClosure(std::unordered_set<int> states) const {
    std::unordered_set<int> closure;
    std::queue<int> queue;
    for (const auto &state : states) {
      if (closure.find(state) != closure.end())
        continue;
      queue.push(state);
      closure.insert(state);
    }
    while (!queue.empty()) {
      int current = queue.front();
      queue.pop();
      if (current < 0 || current >= (int)transitions.size()) continue;
      for (const auto &transition : transitions[current]) {
        if (transition.type == TransitionType::Epsilon) {
          if (closure.find(transition.to) == closure.end()) {
            queue.push(transition.to);
            closure.insert(transition.to);
          }
        }
      }
    }
    return closure;
  }
  /*!
    \brief Advance the NFA to the next states.
    \param current_states The current states of the NFA.
    \param character The character to match.
    \return The next states of the NFA.
  */
  std::unordered_set<int> Advance(std::unordered_set<int> current_states,
                                  char character) const {
    TransitionType t = (character == 'a') ? TransitionType::a : TransitionType::b;
    // epsilon-closure of current states
    auto Sbar = GetEpsilonClosure(current_states);
    std::unordered_set<int> D;
    for (int s : Sbar) {
      if (s < 0 || s >= (int)transitions.size()) continue;
      for (const auto &tr : transitions[s]) {
        if (tr.type == t) {
          D.insert(tr.to);
        }
      }
    }
    // epsilon-closure of destinations
    return GetEpsilonClosure(D);
  }

  /*!
    \brief Check if a state is accepted.
    \param state The state to check.
    \return true if the state is accepted, false otherwise.
  */
  bool IsAccepted(int state) const { return ends.find(state) != ends.end(); }

  /*!
    \brief Return the start state.
    \return The start state.
  */

  int GetStart() const { return start; }

  friend NFA MakeStar(const char &character);
  friend NFA MakePlus(const char &character);
  friend NFA MakeQuestion(const char &character);
  friend NFA MakeSimple(const char &character);
  friend NFA Concatenate(const NFA &nfa1, const NFA &nfa2);
  friend NFA Union(const NFA &nfa1, const NFA &nfa2);
};
class RegexChecker {
private:
  /*!
    \brief This is used to store the regex string.
  */
  NFA nfa;

  static NFA parseAtom(const std::string &re, size_t &i) {
    // expect 'a' or 'b'
    char c = re[i++];
    NFA base = MakeSimple(c);
    if (i < re.size()) {
      if (re[i] == '*') {
        ++i;
        base = MakeStar(c);
      } else if (re[i] == '+') {
        ++i;
        base = MakePlus(c);
      } else if (re[i] == '?') {
        ++i;
        base = MakeQuestion(c);
      }
    }
    return base;
  }
  static NFA parseConcat(const std::string &re, size_t &i) {
    // concatenate atoms until '|' or end
    NFA result;
    bool has = false;
    while (i < re.size() && re[i] != '|') {
      if (re[i] != 'a' && re[i] != 'b') {
        // ignore unexpected
        ++i;
        continue;
      }
      NFA atom = parseAtom(re, i);
      if (!has) {
        result = atom;
        has = true;
      } else {
        result = Concatenate(result, atom);
      }
    }
    
    return result;
  }
  static NFA parseOr(const std::string &re, size_t &i) {
    NFA left = parseConcat(re, i);
    while (i < re.size() && re[i] == '|') {
      ++i;
      NFA right = parseConcat(re, i);
      left = Union(left, right);
    }
    return left;
  }

public:
  /*!
    \brief To check if the string is accepted by the regex.
    \param str The string to be checked.
    \return true if the string is accepted by the regex, false otherwise.
  */
  bool Check(const std::string &str) const {
    std::unordered_set<int> current;
    current.insert(nfa.GetStart());
    auto cur = nfa.GetEpsilonClosure(current);
    for (char ch : str) {
      if (ch != 'a' && ch != 'b') return false;
      cur = nfa.Advance(cur, ch);
    }
    for (int s : cur) {
      if (nfa.IsAccepted(s)) return true;
    }
    return false;
  }
  /*!
    \brief This is used to build the NFA from the regex string.
  */
  RegexChecker(const std::string &regex) {
    size_t i = 0;
    nfa = parseOr(regex, i);
  }
};

/*!
  \brief Return a NFA to match a* or b*.
  \param character The character to match.
  \details This function will create a NFA that matches a* or b*.
*/
NFA MakeStar(const char &character) {
  NFA nfa;
  nfa.start = 0;
  nfa.ends.insert(0);
  nfa.transitions.push_back(std::vector<Transition>());
  if (character == 'a') {
    nfa.transitions[0].push_back({TransitionType::a, 0});
  } else {
    nfa.transitions[0].push_back({TransitionType::b, 0});
  }
  return nfa;
}
/*!
  \brief Return a NFA to match a+ or b+.
  \param character The character to match.
  \details This function will create a NFA that matches a+ or b+.
*/
NFA MakePlus(const char &character) {
  NFA nfa;
  // two states: 0 start (not end), 1 end; char transition 0->1 and loop 1->1
  nfa.start = 0;
  nfa.ends.insert(1);
  nfa.transitions.resize(2);
  if (character == 'a') {
    nfa.transitions[0].push_back({TransitionType::a, 1});
    nfa.transitions[1].push_back({TransitionType::a, 1});
  } else {
    nfa.transitions[0].push_back({TransitionType::b, 1});
    nfa.transitions[1].push_back({TransitionType::b, 1});
  }
  return nfa;
}
/*!
  \brief Return a NFA to match a? or b?.
  \param character The character to match.
  \details This function will create a NFA that matches a? or b?.
*/
NFA MakeQuestion(const char &character) {
  NFA nfa;
  // two states: 0 start, 1 end; epsilon 0->1, and char 0->1
  nfa.start = 0;
  nfa.ends.insert(1);
  nfa.transitions.resize(2);
  nfa.transitions[0].push_back({TransitionType::Epsilon, 1});
  if (character == 'a') {
    nfa.transitions[0].push_back({TransitionType::a, 1});
  } else {
    nfa.transitions[0].push_back({TransitionType::b, 1});
  }
  return nfa;
}

/*!
  \brief Return a NFA to match ...(the first part) ...(the second part).
  \param nfa1 The first NFA to match, for example, it is a.
  \param nfa2 The second NFA to match, for example, it is b.
  \details This function will create a NFA that matches ab.
*/
NFA Concatenate(const NFA &nfa1, const NFA &nfa2) {
  NFA result;
  int size1 = (int)nfa1.transitions.size();
  int size2 = (int)nfa2.transitions.size();
  result.transitions.resize(size1 + size2);
  // copy transitions of nfa1
  for (int i = 0; i < size1; ++i) {
    result.transitions[i] = nfa1.transitions[i];
  }
  // copy transitions of nfa2 with offset
  int offset = size1;
  for (int i = 0; i < size2; ++i) {
    for (const auto &tr : nfa2.transitions[i]) {
      result.transitions[offset + i].push_back({tr.type, tr.to + offset});
    }
  }
  // start is nfa1.start
  result.start = nfa1.start;
  // connect ends of nfa1 to start of nfa2 via epsilon
  for (int e : nfa1.ends) {
    result.transitions[e].push_back({TransitionType::Epsilon, nfa2.start + offset});
  }
  // ends are ends of nfa2 shifted
  for (int e : nfa2.ends) {
    result.ends.insert(e + offset);
  }
  return result;
}
/*!
  \brief Return a NFA to match ... | ...
  \param nfa1 The first NFA to match, for example, it is a.
  \param nfa2 The second NFA to match, for example, it is b.
  \details This function will create a NFA that matches a|b.
*/
NFA Union(const NFA &nfa1, const NFA &nfa2) {
  NFA result;
  int size1 = (int)nfa1.transitions.size();
  int size2 = (int)nfa2.transitions.size();
  int offset1 = 1;
  int offset2 = 1 + size1;
  // total states: 1 new start + size1 + size2
  result.transitions.resize(1 + size1 + size2);
  // set start to 0
  result.start = 0;
  // epsilon edges from new start to both starts
  result.transitions[0].push_back({TransitionType::Epsilon, nfa1.start + offset1});
  result.transitions[0].push_back({TransitionType::Epsilon, nfa2.start + offset2});
  // copy nfa1 transitions with offset1
  for (int i = 0; i < size1; ++i) {
    for (const auto &tr : nfa1.transitions[i]) {
      result.transitions[offset1 + i].push_back({tr.type, tr.to + offset1});
    }
  }
  // copy nfa2 transitions with offset2
  for (int i = 0; i < size2; ++i) {
    for (const auto &tr : nfa2.transitions[i]) {
      result.transitions[offset2 + i].push_back({tr.type, tr.to + offset2});
    }
  }
  // ends are union of both, shifted
  for (int e : nfa1.ends) result.ends.insert(e + offset1);
  for (int e : nfa2.ends) result.ends.insert(e + offset2);
  return result;
}

/*!
  \brief Return a NFA to match a, or return a NFA to match b.
  \param character The character to match.
  \return The required NFA.
*/
NFA MakeSimple(const char &character) {
  NFA nfa;
  nfa.start = 0;
  nfa.ends.insert(1);
  nfa.transitions.resize(2);
  if (character == 'a') {
    nfa.transitions[0].push_back({TransitionType::a, 1});
  } else {
    nfa.transitions[0].push_back({TransitionType::b, 1});
  }
  return nfa;
}
} // namespace Grammar
