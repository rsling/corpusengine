let RegexFilterMeta = {
    "all": {
        value: "all",
        labelId: "all",
        regex: ".*"
    },
    "startingWith": {
        value: "startingWith",
        labelId: "startingWith",
        regex: "{key}.*",
        keyword: true
    },
    "endingWith": {
        value: "endingWith",
        labelId: "endingWith",
        regex: ".*{key}",
        keyword: true
    },
    "containing": {
        value: "containing",
        labelId: "containing",
        regex: ".*{key}.*",
        keyword: true
    },
    "exactMatch": {
        value: "exactMatch",
        labelId: "exactMatch",
        regex: "^{key}$",
        keyword: true
    },
    "notContaining": {
        value: "notContaining",
        labelId: "notContaining",
        regex: "^(?!.*{key}).*$",
        keyword: true
    },
    "matchingRegex": {
        value: "matchingRegex",
        labelId: "matchingRegex",
        regex: "{key}",
        keyword: true
    },
    "fromList": {
        value: "fromList",
        labelId: "fromList",
        regex: "{key}"
    }
}

export default RegexFilterMeta