/**
 * implement a container like std::linked_hashmap
 */
#ifndef SJTU_LINKEDHASHMAP_HPP
#define SJTU_LINKEDHASHMAP_HPP

// only for std::equal_to<T> and std::hash<T>
#include <functional>
#include <cstddef>
#include <cstdlib>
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
    static constexpr float load_factor = 0.75f;
    static constexpr size_t initial_bucket_count = 16;

    Hash hasher;
    Equal key_equal;

    struct Node {
        pair<const Key, T> *data;
        Node *prev;
        Node *next;
        Node *hash_next;  // for chaining in hash table

        Node(const pair<const Key, T> &val) : data(new pair<const Key, T>(val)), prev(nullptr), next(nullptr), hash_next(nullptr) {}

        ~Node() {
            delete data;
        }
    };

    Node **buckets;
    size_t bucket_count;
    size_t element_count;
    Node *head;
    Node *tail;

    void initialize_buckets(size_t count) {
        bucket_count = count;
        buckets = new Node*[bucket_count];
        for (size_t i = 0; i < bucket_count; ++i) {
            buckets[i] = nullptr;
        }
    }

    void clear_buckets() {
        for (size_t i = 0; i < bucket_count; ++i) {
            buckets[i] = nullptr;
        }
    }

    void rehash(size_t new_bucket_count) {
        Node **old_buckets = buckets;

        initialize_buckets(new_bucket_count);

        for (Node *node = head; node != nullptr; node = node->next) {
            size_t hash_val = hasher(node->data->first) % bucket_count;
            node->hash_next = buckets[hash_val];
            buckets[hash_val] = node;
        }

        delete[] old_buckets;
    }

    void insert_node(Node *node) {
        if (tail == nullptr) {
            head = tail = node;
        } else {
            tail->next = node;
            node->prev = tail;
            tail = node;
        }
    }

    void remove_node(Node *node) {
        if (node->prev) {
            node->prev->next = node->next;
        } else {
            head = node->next;
        }

        if (node->next) {
            node->next->prev = node->prev;
        } else {
            tail = node->prev;
        }
    }

    Node* find_node(const Key &key) const {
        size_t hash_val = hasher(key) % bucket_count;
        Node *node = buckets[hash_val];
        while (node != nullptr) {
            if (key_equal(node->data->first, key)) {
                return node;
            }
            node = node->hash_next;
        }
        return nullptr;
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
	private:
		linked_hashmap *map;
		Node *node;

		iterator(linked_hashmap *m, Node *n) : map(m), node(n) {}

		friend class linked_hashmap;
		friend class const_iterator;

	public:
		// The following code is written for the C++ type_traits library.
		// Type traits is a C++ feature for describing certain properties of a type.
		// For instance, for an iterator, iterator::value_type is the type that the
		// iterator points to.
		// STL algorithms and containers may use these type_traits (e.g. the following
		// typedef) to work properly.
		// See these websites for more information:
		// https://en.cppreference.com/w/cpp/header/type_traits
		// About value_type: https://blog.csdn.net/u014299153/article/details/72419713
		// About iterator_category: https://en.cppreference.com/w/cpp/iterator
		using difference_type = std::ptrdiff_t;
		using value_type = typename linked_hashmap::value_type;
		using pointer = value_type*;
		using reference = value_type&;
		using iterator_category = std::output_iterator_tag;


		iterator() : map(nullptr), node(nullptr) {}
		iterator(const iterator &other) : map(other.map), node(other.node) {}
		/**
		 * TODO iter++
		 */
		iterator operator++(int) {
			if (node == nullptr) {
				throw invalid_iterator();
			}
			iterator tmp = *this;
			node = node->next;
			return tmp;
		}
		/**
		 * TODO ++iter
		 */
		iterator & operator++() {
			if (node == nullptr) {
				throw invalid_iterator();
			}
			node = node->next;
			return *this;
		}
		/**
		 * TODO iter--
		 */
		iterator operator--(int) {
			if (node == nullptr) {
				if (map->tail == nullptr) {
					throw invalid_iterator();
				}
				node = map->tail;
			} else if (node == map->head) {
				throw invalid_iterator();
			} else {
				node = node->prev;
			}
			iterator tmp = *this;
			return tmp;
		}
		/**
		 * TODO --iter
		 */
		iterator & operator--() {
			if (node == nullptr) {
				if (map->tail == nullptr) {
					throw invalid_iterator();
				}
				node = map->tail;
			} else if (node == map->head) {
				throw invalid_iterator();
			} else {
				node = node->prev;
			}
			return *this;
		}
		/**
		 * a operator to check whether two iterators are same (pointing to the same memory).
		 */
		value_type & operator*() const {
			if (node == nullptr) {
				throw invalid_iterator();
			}
			return *(node->data);
		}
		bool operator==(const iterator &rhs) const {
			return map == rhs.map && node == rhs.node;
		}
		bool operator==(const const_iterator &rhs) const {
			return map == rhs.map && node == rhs.node;
		}
		/**
		 * some other operator for iterator.
		 */
		bool operator!=(const iterator &rhs) const {
			return !(*this == rhs);
		}
		bool operator!=(const const_iterator &rhs) const {
			return !(*this == rhs);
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
		const linked_hashmap *map;
		Node *node;

		const_iterator(const linked_hashmap *m, Node *n) : map(m), node(n) {}

		friend class linked_hashmap;

	public:
		using difference_type = std::ptrdiff_t;
		using value_type = typename linked_hashmap::value_type;
		using pointer = const value_type*;
		using reference = const value_type&;
		using iterator_category = std::output_iterator_tag;

		const_iterator() : map(nullptr), node(nullptr) {}
		const_iterator(const const_iterator &other) : map(other.map), node(other.node) {}
		const_iterator(const iterator &other) : map(other.map), node(other.node) {}

		const_iterator operator++(int) {
			if (node == nullptr) {
				throw invalid_iterator();
			}
			const_iterator tmp = *this;
			node = node->next;
			return tmp;
		}

		const_iterator & operator++() {
			if (node == nullptr) {
				throw invalid_iterator();
			}
			node = node->next;
			return *this;
		}

		const_iterator operator--(int) {
			if (node == nullptr) {
				if (map->tail == nullptr) {
					throw invalid_iterator();
				}
				node = map->tail;
			} else if (node == map->head) {
				throw invalid_iterator();
			} else {
				node = node->prev;
			}
			const_iterator tmp = *this;
			return tmp;
		}

		const_iterator & operator--() {
			if (node == nullptr) {
				if (map->tail == nullptr) {
					throw invalid_iterator();
				}
				node = map->tail;
			} else if (node == map->head) {
				throw invalid_iterator();
			} else {
				node = node->prev;
			}
			return *this;
		}

		const value_type & operator*() const {
			if (node == nullptr) {
				throw invalid_iterator();
			}
			return *(node->data);
		}

		const value_type* operator->() const noexcept {
			return node->data;
		}

		bool operator==(const const_iterator &rhs) const {
			return map == rhs.map && node == rhs.node;
		}

		bool operator!=(const const_iterator &rhs) const {
			return !(*this == rhs);
		}
	};

	/**
	 * TODO two constructors
	 */
	linked_hashmap() : bucket_count(initial_bucket_count), element_count(0), head(nullptr), tail(nullptr) {
		initialize_buckets(bucket_count);
	}

	linked_hashmap(const linked_hashmap &other) : bucket_count(other.bucket_count), element_count(0), head(nullptr), tail(nullptr) {
		initialize_buckets(bucket_count);
		try {
			for (Node *node = other.head; node != nullptr; node = node->next) {
				insert(*(node->data));
			}
		} catch (...) {
			clear();
			delete[] buckets;
			throw;
		}
	}

	/**
	 * TODO assignment operator
	 */
	linked_hashmap & operator=(const linked_hashmap &other) {
		if (this != &other) {
			linked_hashmap tmp(other);
			swap(tmp);
		}
		return *this;
	}

	void swap(linked_hashmap &other) {
		std::swap(buckets, other.buckets);
		std::swap(bucket_count, other.bucket_count);
		std::swap(element_count, other.element_count);
		std::swap(head, other.head);
		std::swap(tail, other.tail);
	}

	/**
	 * TODO Destructors
	 */
	~linked_hashmap() {
		clear();
		delete[] buckets;
	}

	/**
	 * TODO
	 * access specified element with bounds checking
	 * Returns a reference to the mapped value of the element with key equivalent to key.
	 * If no such element exists, an exception of type `index_out_of_bound'
	 */
	T & at(const Key &key) {
		Node *node = find_node(key);
		if (node == nullptr) {
			throw index_out_of_bound();
		}
		return node->data->second;
	}

	const T & at(const Key &key) const {
		Node *node = find_node(key);
		if (node == nullptr) {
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
		Node *node = find_node(key);
		if (node != nullptr) {
			return node->data->second;
		}
		// Insert new element
		value_type val(key, T());
		auto result = insert(val);
		return result.first->second;
	}

	/**
	 * behave like at() throw index_out_of_bound if such key does not exist.
	 */
	const T & operator[](const Key &key) const {
		return at(key);
	}

	/**
	 * return a iterator to the beginning
	 */
	iterator begin() {
		return iterator(this, head);
	}

	const_iterator cbegin() const {
		return const_iterator(this, head);
	}

	/**
	 * return a iterator to the end
	 * in fact, it returns past-the-end.
	 */
	iterator end() {
		return iterator(this, nullptr);
	}

	const_iterator cend() const {
		return const_iterator(this, nullptr);
	}

	/**
	 * checks whether the container is empty
	 * return true if empty, otherwise false.
	 */
	bool empty() const {
		return element_count == 0;
	}

	/**
	 * returns the number of elements.
	 */
	size_t size() const {
		return element_count;
	}

	/**
	 * clears the contents
	 */
	void clear() {
		Node *current = head;
		while (current != nullptr) {
			Node *next = current->next;
			delete current;
			current = next;
		}
		head = tail = nullptr;
		element_count = 0;
		clear_buckets();
	}

	/**
	 * insert an element.
	 * return a pair, the first of the pair is
	 *   the iterator to the new element (or the element that prevented the insertion),
	 *   the second one is true if insert successfully, or false.
	 */
	pair<iterator, bool> insert(const value_type &value) {
		// Check if key already exists
		Node *existing = find_node(value.first);
		if (existing != nullptr) {
			return pair<iterator, bool>(iterator(this, existing), false);
		}

		// Check if rehash is needed
		if (element_count >= bucket_count * load_factor) {
			rehash(bucket_count * 2);
		}

		// Create new node
		Node *new_node = new Node(value);

		// Insert into linked list
		insert_node(new_node);

		// Insert into hash table
		size_t hash_val = hasher(value.first) % bucket_count;
		new_node->hash_next = buckets[hash_val];
		buckets[hash_val] = new_node;

		element_count++;
		return pair<iterator, bool>(iterator(this, new_node), true);
	}

	/**
	 * erase the element at pos.
	 *
	 * throw if pos pointed to a bad element (pos == this->end() || pos points an element out of this)
	 */
	void erase(iterator pos) {
		if (pos.node == nullptr || pos.map != this) {
			throw invalid_iterator();
		}

		Node *node = pos.node;
		Key key = node->data->first;

		// Remove from hash table
		size_t hash_val = hasher(key) % bucket_count;
		Node **current = &buckets[hash_val];
		while (*current != nullptr) {
			if (*current == node) {
				*current = node->hash_next;
				break;
			}
			current = &(*current)->hash_next;
		}

		// Remove from linked list
		remove_node(node);

		delete node;
		element_count--;
	}

	/**
	 * Returns the number of elements with key
	 *   that compares equivalent to the specified argument,
	 *   which is either 1 or 0
	 *     since this container does not allow duplicates.
	 */
	size_t count(const Key &key) const {
		return find_node(key) != nullptr ? 1 : 0;
	}

	/**
	 * Finds an element with key equivalent to key.
	 * key value of the element to search for.
	 * Iterator to an element with key equivalent to key.
	 *   If no such element is found, past-the-end (see end()) iterator is returned.
	 */
	iterator find(const Key &key) {
		Node *node = find_node(key);
		return node != nullptr ? iterator(this, node) : end();
	}

	const_iterator find(const Key &key) const {
		Node *node = find_node(key);
		return node != nullptr ? const_iterator(this, node) : cend();
	}
};

}

#endif