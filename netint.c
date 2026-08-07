#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <endian.h>
#include <limits.h>

typedef struct
{
	enum
	{
		I16 = 16,
		I32 = 32,
		I64 = 64,
		AUTO
	} width;
	bool sign;
	bool hex;
	bool dec;
	bool quiet;
} flags_t;

typedef struct _node
{
	struct _node* next;
	uint64_t val;
} node_t;

void free_nodes(node_t*);

node_t* read_commandline(int argc, char** argv, flags_t* outflags)
{
	node_t* ret = NULL;
	node_t* curr = NULL;
	if (!outflags)
	{
		return NULL;
	}

	outflags->hex = true;
	outflags->dec = true;
	outflags->quiet = false;
	outflags->width = AUTO;
	outflags->sign = false;
	int w;

	for (int i = 1; i < argc; ++i)
	{
		if (argv[i][0] == '-')
		{
			switch (argv[i][1])
			{
			case 'd':
				outflags->hex = false;
				outflags->dec = true;
				break;
			case 'h':
				outflags->hex = true;
				outflags->dec = false;
				break;
			case 'q':
				outflags->quiet = true;
				break;
			case 'i':
				if (i + 1 >= argc)
				{
					fprintf(stderr, "-i requires an argument\n");
					free_nodes(ret);
					return NULL;
				}
				w = atoi(argv[++i]);
				if (w != 16 && w != 32 && w != 64)
				{
					fprintf(stderr, "Unknown integer width: %d\n", w);
					free_nodes(ret);
					return NULL;
				}
				outflags->width = w;
				break;
			case 's':
				outflags->sign = true;
				break;
			default:
				fprintf(stderr, "Unknown flag %s\n", argv[i]);
				free_nodes(ret);
				return NULL;
			}
		}
		else
		{
			node_t* n = (node_t*)malloc(sizeof(node_t));
			char* end;
			errno = 0;
			n->val = strtoull(argv[i], &end, 0);
			if (errno != 0 || *end != '\0')
			{
				fprintf(stderr, "Invalid value: %s\n", argv[i]);
				free(n);
				free_nodes(ret);
				return NULL;
			}
			n->next = NULL;
			if (curr == NULL)
			{
				ret = n;
				curr = n;
			}
			else
			{
				curr->next = n;
				curr = n;
			}
		}
	}
	return ret;
}

void free_nodes(node_t* list)
{
	node_t* next = NULL;
	while (list)
	{
		next = list->next;
		free(list);
		list = next;
	}
}

void print_int(uint64_t val, flags_t flags)
{
	if (flags.width == AUTO)
	{
		if (flags.sign)
		{
			int64_t sval = (int64_t)val;
			if (sval >= INT16_MIN && sval <= INT16_MAX)
				flags.width = I16;
			else if (sval >= INT32_MIN && sval <= INT32_MAX)
				flags.width = I32;
			else
				flags.width = I64;
		}
		else
		{
			if (val <= UINT16_MAX)
				flags.width = I16;
			else if (val <= UINT32_MAX)
				flags.width = I32;
			else
				flags.width = I64;
		}
	}

	switch (flags.width)
	{
	case I16: {
		uint16_t net = (uint16_t)val;
		uint16_t host = be16toh(net);
		if (flags.hex)
		{
			if (flags.quiet) printf("0x%04" PRIx16, host);
			else printf("0x%04" PRIx16 ": 0x%04" PRIx16, net, host);
		}
		else if (flags.sign)
		{
			if (flags.quiet) printf("%" PRId16, (int16_t)host);
			else printf("%" PRId16 ": %" PRId16, (int16_t)net, (int16_t)host);
		}
		else
		{
			if (flags.quiet) printf("%" PRIu16, host);
			else printf("%" PRIu16 ": %" PRIu16, net, host);
		}
		break;
	}
	case I32: {
		uint32_t net = (uint32_t)val;
		uint32_t host = be32toh(net);
		if (flags.hex)
		{
			if (flags.quiet) printf("0x%08" PRIx32, host);
			else printf("0x%08" PRIx32 ": 0x%08" PRIx32, net, host);
		}
		else if (flags.sign)
		{
			if (flags.quiet) printf("%" PRId32, (int32_t)host);
			else printf("%" PRId32 ": %" PRId32, (int32_t)net, (int32_t)host);
		}
		else
		{
			if (flags.quiet) printf("%" PRIu32, host);
			else printf("%" PRIu32 ": %" PRIu32, net, host);
		}
		break;
	}
	case I64: {
		uint64_t net = val;
		uint64_t host = be64toh(net);
		if (flags.hex)
		{
			if (flags.quiet) printf("0x%016" PRIx64, host);
			else printf("0x%016" PRIx64 ": 0x%016" PRIx64, net, host);
		}
		else if (flags.sign)
		{
			if (flags.quiet) printf("%" PRId64, (int64_t)host);
			else printf("%" PRId64 ": %" PRId64, (int64_t)net, (int64_t)host);
		}
		else
		{
			if (flags.quiet) printf("%" PRIu64, host);
			else printf("%" PRIu64 ": %" PRIu64, net, host);
		}
		break;
	}
	default:
		fprintf(stderr, "Fatal internal error\n");
		return;
	}
	printf("\n");
}

int main(int argc, char** argv)
{
	flags_t flags;
	node_t* list;

	list = read_commandline(argc, argv, &flags);

	while (list != NULL)
	{
		node_t* next = list->next;
		print_int(list->val, flags);
		free(list);
		list = next;
	}

	return 0;
}
