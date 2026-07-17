/**
 * implement a container like std::linked_hashmap
 */
#ifndef SJTU_LINKEDHASHMAP_HPP
#define SJTU_LINKEDHASHMAP_HPP

// only for std::equal_to<T> and std::hash<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {
    /**
     * In linked_hashmap, iteration ordering is differ from map,
     * which is the order in which keys were inserted into the map.
     * You should maintain a doubly-linked list running through all
     * of its entries to keep the correct iteration order.
     *
     * Note that insertion order is not affected if a key is re-inserted
     * into the map.
     */

template<
	class Key,
	class T,
	class Hash = std::hash<Key>,
	class Equal = std::equal_to<Key>
> class linked_hashmap {
public:
	/**
	 * the internal type of data.
	 * it should have a default constructor, a copy constructor.
	 * You can use sjtu::linked_hashmap as value_type by typedef.
	 */
	typedef pair<const Key, T> value_type;

private:
	struct Node {
		value_type* data;  // pointer to allow null for sentinels
		Node* next;      // next in hash bucket
		Node* prev;      // previous in doubly-linked list
		Node* nextDLL;   // next in doubly-linked list
		
		Node() : data(nullptr), next(nullptr), prev(nullptr), nextDLL(nullptr) {}
		Node(const value_type& d) : data(new value_type(d)), next(nullptr), prev(nullptr), nextDLL(nullptr) {}
		
		~Node() {
			if (data) delete data;
		}
	};
	
	Node* head;           // head of doubly-linked list (sentinel)
	Node* tail;           // tail of doubly-linked list (sentinel)
	Node** buckets;       // hash table buckets
	size_t bucketSize;    // number of buckets
	size_t sz;            // number of elements
	Hash hasher;
	Equal equaler;
	
	static constexpr size_t DEFAULT_BUCKET_SIZE = 16;
	static constexpr double LOAD_FACTOR_THRESHOLD = 0.75;
	
	size_t hashIndex(const Key& key) const {
		return hasher(key) % bucketSize;
	}
	
	void rehash(size_t newBucketSize) {
		Node** newBuckets = new Node*[newBucketSize]();
		for (Node* cur = head->nextDLL; cur != tail; cur = cur->nextDLL) {
			size_t idx = hasher(cur->data->first) % newBucketSize;
			cur->next = newBuckets[idx];
			newBuckets[idx] = cur;
		}
		delete[] buckets;
		buckets = newBuckets;
		bucketSize = newBucketSize;
	}
	
	void init() {
		bucketSize = DEFAULT_BUCKET_SIZE;
		buckets = new Node*[bucketSize]();
		sz = 0;
		head = new Node();  // sentinel - null data
		tail = new Node();  // sentinel - null data
		head->nextDLL = tail;
		tail->prev = head;
	}
	
	void copyFrom(const linked_hashmap& other) {
		init();
		for (Node* cur = other.head->nextDLL; cur != other.tail; cur = cur->nextDLL) {
			insert(*(cur->data));
		}
	}
	
	void destroy() {
		clear();
		delete head;
		delete tail;
		delete[] buckets;
	}
	
	Node* findNode(const Key& key) const {
		size_t idx = hashIndex(key);
		for (Node* cur = buckets[idx]; cur != nullptr; cur = cur->next) {
			if (cur->data && equaler(cur->data->first, key)) {
				return cur;
			}
		}
		return nullptr;
	}
	
	void unlinkNode(Node* node) {
		// Only unlink if the node is in the linked list (has valid links)
		if (node->prev) node->prev->nextDLL = node->nextDLL;
		if (node->nextDLL) node->nextDLL->prev = node->prev;
	}
	
	void linkAtEnd(Node* node) {
		node->prev = tail->prev;
		node->nextDLL = tail;
		tail->prev->nextDLL = node;
		tail->prev = node;
	}
	
public:
	/**
	 * see BidirectionalIterator at CppReference for help.
	 *
	 * if there is anything wrong throw invalid_iterator.
	 *     like it = linked_hashmap.begin(); --it;
	 *       or it = linked_hashmap.end(); ++end();
	 */
	class const_iterator;
	class iterator {
	public:
		/**
		 * TODO add data members
		 *   just add whatever you want.
		 */
		Node* node;
		const linked_hashmap* map;
		
		// The following code is written for the C++ type_traits library.
		// Type traits is a C++ feature for describing certain properties of a type.
		// For instance, for an iterator, iterator::value_type is the type that the
		// iterator points to.
		// STL algorithms and containers may use these type_traits (e.g. the following
		// typedef) to work properly.
		// See these websites for more information:
		// https://en.cppreference.com/w/cpp/header/type_traits
		// About value_type: https://blog.csdn.net/u014299153/article/details/72419713
		// About iterator_category: https://blog.csdn.net/u014299153/article/details/72490008
		using difference_type = std::ptrdiff_t;
		using value_type = typename linked_hashmap::value_type;
		using pointer = value_type*;
		using reference = value_type&;
		using iterator_category = std::output_iterator_tag;


		iterator() : node(nullptr), map(nullptr) {
			// TODO
		}
		iterator(Node* n, const linked_hashmap* m) : node(n), map(m) {
		}
		iterator(const iterator &other) : node(other.node), map(other.map) {
			// TODO
		}
		/**
		 * TODO iter++
		 */
		iterator operator++(int) {
			iterator tmp = *this;
			if (node) node = node->nextDLL;
			return tmp;
		}
		/**
		 * TODO ++iter
		 */
		iterator & operator++() {
			if (node) node = node->nextDLL;
			return *this;
		}
		/**
		 * TODO iter--
		 */
		iterator operator--(int) {
			iterator tmp = *this;
			if (node) node = node->prev;
			return tmp;
		}
		/**
		 * TODO --iter
		 */
		iterator & operator--() {
			if (node) node = node->prev;
			return *this;
		}
		/**
		 * a operator to check whether two iterators are same (pointing to the same memory).
		 */
		value_type & operator*() const {
			return *(node->data);
		}
		bool operator==(const iterator &rhs) const {
			return node == rhs.node;
		}
		bool operator==(const const_iterator &rhs) const {
			return node == rhs.node;
		}
		/**
		 * some other operator for iterator.
		 */
		bool operator!=(const iterator &rhs) const {
			return node != rhs.node;
		}
		bool operator!=(const const_iterator &rhs) const {
			return node != rhs.node;
		}

		/**
		 * for the support of it->first.
		 * See <http://kelvinh.github.io/blog/2013/11/20/overloading-of-member-access-operator-dash-greater-than-symbol-in-cpp/> for help.
		 */
		value_type* operator->() const noexcept {
			return node->data;
		}
	};

	class const_iterator {
		// it should has similar member method as iterator.
		//  and it should be able to construct from an iterator.
		public:
			Node* node;
		private:
			const linked_hashmap* map;
		public:
			const_iterator() : node(nullptr), map(nullptr) {
				// TODO
			}
			const_iterator(Node* n, const linked_hashmap* m) : node(n), map(m) {
			}
			const_iterator(const const_iterator &other) : node(other.node), map(other.map) {
				// TODO
			}
			const_iterator(const iterator &other) : node(other.node), map(other.map) {
				// TODO
			}
			
			// And other methods in iterator.
			const_iterator operator++(int) {
				const_iterator tmp = *this;
				if (node) node = node->nextDLL;
				return tmp;
			}
			const_iterator & operator++() {
				if (node) node = node->nextDLL;
				return *this;
			}
			const_iterator operator--(int) {
				const_iterator tmp = *this;
				if (node) node = node->prev;
				return tmp;
			}
			const_iterator & operator--() {
				if (node) node = node->prev;
				return *this;
			}
			
			value_type & operator*() const {
				return *(node->data);
			}
			bool operator==(const const_iterator &rhs) const {
				return node == rhs.node;
			}
			bool operator==(const iterator &rhs) const {
				return node == rhs.node;
			}
			bool operator!=(const const_iterator &rhs) const {
				return node != rhs.node;
			}
			bool operator!=(const iterator &rhs) const {
				return node != rhs.node;
			}
			
			value_type* operator->() const noexcept {
				return node->data;
			}
	};

	/**
	 * TODO two constructors
	 */
	linked_hashmap() {
		init();
	}
	linked_hashmap(const linked_hashmap &other) {
		copyFrom(other);
	}

	/**
	 * TODO assignment operator
	 */
	linked_hashmap & operator=(const linked_hashmap &other) {
		if (this != &other) {
			destroy();
			copyFrom(other);
		}
		return *this;
	}

	/**
	 * TODO Destructors
	 */
	~linked_hashmap() {
		destroy();
	}

	/**
	 * TODO
	 * access specified element with bounds checking
	 * Returns a reference to the mapped value of the element with key equivalent to key.
	 * If no such element exists, an exception of type `index_out_of_bound'
	 */
	T & at(const Key &key) {
		Node* node = findNode(key);
		if (!node) {
			throw index_out_of_bound();
		}
		return node->data->second;
	}
	const T & at(const Key &key) const {
		Node* node = findNode(key);
		if (!node) {
			throw index_out_of_bound();
		}
		return node->data->second;
	}

	/**
	 * TODO
	 * access specified element
	 * Returns a reference to the value that is mapped to a key equivalent to key,
	 *   performing an insertion if such key does not already exist.
	 */
	T & operator[](const Key &key) {
		Node* node = findNode(key);
		if (!node) {
			value_type vt(key, T());
			insert(vt);
			node = findNode(key);
		}
		return node->data->second;
	}

	/**
	 * behave like at() throw index_out_of_bound if such key does not exist.
	 */
	const T & operator[](const Key &key) const {
		Node* node = findNode(key);
		if (!node) {
			throw index_out_of_bound();
		}
		return node->data->second;
	}

	/**
	 * return a iterator to the beginning
	 */
	iterator begin() {
		return iterator(head->nextDLL, this);
	}
	const_iterator cbegin() const {
		return const_iterator(head->nextDLL, this);
	}

	/**
	 * return a iterator to the end
	 * in fact, it returns past-the-end.
	 */
	iterator end() {
		return iterator(tail, this);
	}
	const_iterator cend() const {
		return const_iterator(tail, this);
	}

	/**
	 * checks whether the container is empty
	 * return true if empty, otherwise false.
	 */
	bool empty() const {
		return sz == 0;
	}

	/**
	 * returns the number of elements.
	 */
	size_t size() const {
		return sz;
	}

	/**
	 * clears the contents
	 */
	void clear() {
		for (Node* cur = head->nextDLL; cur != tail;) {
			Node* next = cur->nextDLL;
			delete cur;
			cur = next;
		}
		head->nextDLL = tail;
		tail->prev = head;
		sz = 0;
		delete[] buckets;
		bucketSize = DEFAULT_BUCKET_SIZE;
		buckets = new Node*[bucketSize]();
	}

	/**
	 * insert an element.
	 * return a pair, the first of the pair is
	 *   the iterator to the new element (or the element that prevented the insertion),
	 *   the second one is true if insert successfully, or false.
	 */
	pair<iterator, bool> insert(const value_type &value) {
		Node* existing = findNode(value.first);
		if (existing) {
			return pair<iterator, bool>(iterator(existing, this), false);
		}
		
		if (sz + 1 > bucketSize * LOAD_FACTOR_THRESHOLD) {
			rehash(bucketSize * 2);
		}
		
		Node* newNode = new Node(value);
		size_t idx = hashIndex(value.first);
		newNode->next = buckets[idx];
		buckets[idx] = newNode;
		
		linkAtEnd(newNode);
		sz++;
		
		return pair<iterator, bool>(iterator(newNode, this), true);
	}

	/**
	 * erase the element at pos.
	 *
	 * throw if pos pointed to a bad element (pos == this->end() || pos points an element out of this)
	 */
	void erase(iterator pos) {
		if (pos == end() || pos.node == nullptr || pos.node->data == nullptr) {
			throw invalid_iterator();
		}
		Node* node = pos.node;

		// Remove from hash bucket
		size_t idx = hashIndex(node->data->first);
		Node* prev = nullptr;
		for (Node* cur = buckets[idx]; cur != nullptr; cur = cur->next) {
			if (cur == node) {
				if (prev) prev->next = node->next;
				else buckets[idx] = node->next;
				break;
			}
			prev = cur;
		}
		
		// Save the dll links before unlinking
		Node* prevDLL = node->prev;
		Node* nextDLL = node->nextDLL;
		
		unlinkNode(node);
		delete node;
		sz--;
	}

	/**
	 * Returns the number of elements with key
	 *   that compares equivalent to the specified argument,
	 *   which is either 1 or 0
	 *     since this container does not allow duplicates.
	 */
	size_t count(const Key &key) const {
		return findNode(key) ? 1 : 0;
	}

	/**
	 * Finds an element with key equivalent to key.
	 * key value of the element to search for.
	 * Iterator to an element with key equivalent to key.
	 *   If no such element is found, past-the-end (see end()) iterator is returned.
	 */
	iterator find(const Key &key) {
		Node* node = findNode(key);
		return iterator(node ? node : tail, this);
	}
	const_iterator find(const Key &key) const {
		Node* node = findNode(key);
		return const_iterator(node ? node : tail, this);
	}
};

}

#endif