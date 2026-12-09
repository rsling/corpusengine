// Syntax tree and tree walker of the regular-expression optimizer
// (regexopt.hh). Not compiled on its own: regexopt.y includes it in its
// prologue, after the standard headers and "using namespace std".
//   Node        node of the syntax tree built by the grammar
//   TreeWalker  turns the tree into a stream of candidate IDs, intersecting
//               (QAndNode) the ID lists of the character n-grams that every
//               match must contain and uniting (QOrNode) alternatives

#include "regexopt.hh"

// Kinds of syntax tree nodes.
//   STR_TYPE        one character: a literal, an escaped character such as
//                   "\." or a bracket expression such as "[a-z]"; also the
//                   "^" and "$" value boundaries added by TreeWalker
//   OR_TYPE         alternatives (children separated by "|")
//   AND_TYPE        concatenation of the children
//   ONE_TYPE        the child repeated one or more times ("+", "{1,n}")
//   TWO_TYPE        the child repeated two or more times ("{2,}" etc.)
//   SEPARATOR_TYPE  anything that matches unknown text (".", "^", "$",
//                   back references, "\w" etc., optional parts, "()"),
//                   which interrupts the sequence of known characters
enum NodeType { STR_TYPE, OR_TYPE, AND_TYPE, ONE_TYPE, TWO_TYPE, SEPARATOR_TYPE };

// Node of the syntax tree. Children form a singly linked list (first,
// next, ..., last). A node owns its children and deletes them; parent
// nodes are created with their first child by the static create
// functions.
class Node {
private:
	Node() {
		;
	}
	Node(NodeType ntype, Node *child = NULL) : type(ntype), first(child), last(child), next(NULL) {
		;
	}
public:
	~Node() {
		Node *curr = first;
		Node *next;
		while(curr != NULL) {
			next = curr->next;
			delete curr;
			curr = next;
		}
	}
	NodeType type;
	Node *first, *last, *next;  // first and last child, next sibling
	string str;                 // STR_TYPE: the character as written
	bool isRegex;               // STR_TYPE: str is a bracket expression

	// Appends `child` to the children; there must be a first child.
	void addChild(Node *child) {
		last->next = child;
		last = child;
	}

	// Each create function returns a new node: a STR_TYPE leaf, or a node
	// of the given type with `firstChild` (or `child`) as only child.
	static Node *createStr(string str, bool isRegex) {
		Node *n = new Node(STR_TYPE);
		n->str = str;
		n->isRegex = isRegex;
		return n;
	}
	static Node *createOr(Node *firstChild) {
		return new Node(OR_TYPE, firstChild);
	}
	static Node *createAnd(Node *firstChild) {
		return new Node(AND_TYPE, firstChild);
	}
	static Node *createOneAndMore(Node *child) {
		return new Node(ONE_TYPE, child);
	}
	static Node *createTwoAndMore(Node *child) {
		return new Node(TWO_TYPE, child);
	}
	static Node *createSeparator() {
		return new Node(SEPARATOR_TYPE);
	}

	friend std::ostream &operator<<(std::ostream &os, Node const &m);
};

// Writes the tree rooted at `m` in a compact form for debugging, e.g.
// "AND(STR<a>STRre<[bc]>SEP)".
std::ostream &operator<<(std::ostream &os, Node const &m) {
	switch(m.type) {
	case STR_TYPE:
		os << "STR";
		if(m.isRegex) {
			os << "re<" << m.str << ">";
		} else {
			os << "<" << m.str << ">";
		}
		break;
	case OR_TYPE:
		os << "OR";
		break;
	case AND_TYPE:
		os << "AND";
		break;
	case ONE_TYPE:
		os << "ONE";
		break;
	case TWO_TYPE:
		os << "TWO";
		break;
	case SEPARATOR_TYPE:
		os << "SEP";
		break;
	default:
		os << "UNK";
		break;
	}

	if(m.first) {
		os << "(";
		Node *curr = m.first;
		Node *next;
		while(curr != NULL) {
			next = curr->next;
			os << *curr;
			curr = next;
		}
		os << ")";
	}
	return os;
}

// Converts a syntax tree into a stream of candidate IDs. Walking the tree,
// it collects runs of consecutive known characters (STR_TYPE nodes, with
// "^" and "$" added where the run starts or ends the pattern); each run
// becomes the intersection of the ID lists of its n-grams in the ".regex"
// attribute. Runs are intersected along a concatenation and united over
// alternatives. A NULL stream means "no restriction". Used only through
// the static walk function.
class TreeWalker {
private:
	Node *firstNode, *lastNode;  // the "^" and "$" boundary nodes, owned
	vector<Node*> nodes;         // current run of characters, not owned
	WordList *a;                 // the ".regex" n-gram attribute

	TreeWalker(WordList *a) : a(a) {
		nodes.reserve (32);
		firstNode = Node::createStr("^", false);
		lastNode = Node::createStr("$", false);
	}

	~TreeWalker() {
		nodes.clear();
		delete firstNode;
		delete lastNode;
	}

	// Appends a character node to the current run.
	void add(Node *n) {
		nodes.push_back(n);
	}

	// Returns whether the current run is not empty.
	bool hasNodes() {
		return !nodes.empty();
	}

	// Converts the current run into a stream and clears it: one lookup for
	// up to 3 characters, else the intersection of all its trigrams.
	FastStream *nodes2fs () {
	    size_t len = nodes.size();
	    FastStream *f = NULL;
	    if (len <= 3) {
	        f = str2fs (0, len);
	    } else {
	    	f = str2fs (0, 3);
		    for (size_t i = 1; i <= len - 3; i++)
		        f = new QAndNode (f, str2fs (i, i + 3));
	    }
	    nodes.clear();
	    return f;
	}

	// Returns the IDs of the values containing the n-gram formed by the
	// run nodes from `from` to `to` (exclusive). Without bracket
	// expressions, the n-gram is looked up directly (escapes removed);
	// otherwise it is matched as a regular expression ("^" and "$"
	// escaped) against the n-gram lexicon and the ID lists of all
	// matching n-grams are united.
	FastStream *str2fs (int from, int to) {
		bool isRegex = false;
	    vector<Node*>::const_iterator end = nodes.begin() + to;
	    for (vector<Node*>::const_iterator it = nodes.begin() + from; it != end; it++) {
	        if ((*it)->isRegex) {
	            isRegex = true;
	            break;
	        }
	    }
	    ostringstream oss;
	    for (vector<Node*>::const_iterator it = nodes.begin() + from; it != end; it++) {
	        if (!isRegex && (*it)->str[0] == '\\') {
	            oss << (*it)->str.substr(1);
	        } else {
	        	if (isRegex && ((*it)->str[0] == '^' || (*it)->str[0] == '$'))
	            	oss << '\\';
	            oss << (*it)->str;
	        }
	    }
	    string str = oss.str();
	// DEBUG: fprintf (stderr, "str2fs: %s, is_regex = %d\n", str.c_str(), is_regex);
	    if (!isRegex) {
	        return a->dynid2srcids (a->str2id (str.c_str()));
	    }
	    FastStream *fs = new Gen2Fast<int> (a->regexp2ids (str.c_str(), false));
	    Position id;
	    vector<FastStream*> *fsv = new vector<FastStream*>();
	    fsv->reserve (32);
	    while ((id = fs->next()) < fs->final())
	        fsv->push_back (a->dynid2srcids (id));
	    delete fs;
	    return QOrVNode::create (fsv);
	}

	// Walks the subtree `tree`, adding its characters to the current run
	// and returning the stream of the runs it completes (NULL if none).
	//   isFirst, isLast: whether the subtree is at the start or the end of
	//                    the whole pattern, so that "^" or "$" is added
	FastStream *walk(Node *tree, bool isFirst, bool isLast) {
		FastStream *f = NULL;
		switch (tree->type) {
		case STR_TYPE:
			if (isFirst)
				add(firstNode);
			add(tree);
			if (isLast)
				add(lastNode);
			break;
		case OR_TYPE:
		{
			if (hasNodes()) {
				f = nodes2fs();
			}
			FastStream* p = walkOrNode(tree, isFirst, isLast);
			if (p != NULL && f != NULL) {
				f = new QAndNode(f, p);
			} else if (p != NULL) {
				f = p;
			}
			break;
		}
		case AND_TYPE:
			if (tree->first == tree->last) {
				f = walk(tree->first, isFirst, isLast);
			} else {
				for(Node *curr = tree->first; curr != NULL; curr = curr->next) {
					FastStream *p = walk(curr, isFirst && curr == tree->first, isLast && curr == tree->last);
					if (p != NULL && f != NULL)
						f = new QAndNode(f, p);
					else if (p != NULL)
						f = p;
				} 
			}
			if (hasNodes()) {
				FastStream *p = nodes2fs();
				if (f != NULL)
					f = new QAndNode(f, p);
				else
					f = p;
			}
			break;
		case TWO_TYPE:
		case ONE_TYPE:
			if (isFirst)
				add(firstNode);
			f = walk(tree->first, false, false);
			if (hasNodes()) {
				if (f != NULL) {
					f = new QAndNode(f, nodes2fs());
				} else {
					f = nodes2fs();
				}
			}
			// if (isLast)
			//	add(lastNode);
			break;
		case SEPARATOR_TYPE:
			if (hasNodes())
				return nodes2fs();
			break;
		default:
			throw new RegexOptException("unrecognized type in regexopt TreeWalker");
		}
		return f;
	}
	// Walks each alternative of `orNode` and returns the union of their
	// streams; alternatives that yield NULL are left out.
	FastStream *walkOrNode(Node *orNode, bool isFirst, bool isLast) {
		FastStream *f = NULL;
		for(Node *curr = orNode->first; curr != NULL; curr = curr->next) {
			FastStream *p = walk(curr, isFirst, isLast);
			if (p != NULL && f != NULL) {
				f = new QOrNode(f, p);
			} else if (p != NULL) {
				f = p;
			}
		}
		return f;
	}
public:
	// Returns the candidate ID stream for the syntax tree `tree` using the
	// n-gram attribute `a`, or NULL if the tree yields no restriction. The
	// tree is not deleted.
	static FastStream *walk(WordList *a, Node *tree) {
		TreeWalker t(a);
		// std::cerr << *tree << std::endl;
		FastStream *f = t.walk(tree, true, true);
		return f;
	}
};
