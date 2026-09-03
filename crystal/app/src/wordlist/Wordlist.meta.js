const Meta = {
    operators:{
        AND: 1,
        OR: 2
    },
    filterList: {
        "basic": ["all", "startingWith", "endingWith", "containing"],
        "advanced": ["all", "startingWith", "endingWith", "containing", "matchingRegex", "fromList"]
    },
    wlnumsList: [{
        labelId: "frequency",
        value: "frq",
        tooltip: "t_id:frequency"
    },{
        labelId: "relfreq",
        value: "relfreq",
        tooltip: "t_id:relfreq"
    }, {
        labelId: "wl.docf",
        value: "docf",
        tooltip: "t_id:docf",
        label_fullId: "wl.docf_full"
    }, {
        labelId: "reldocf",
        value: "reldocf",
        tooltip: "t_id:reldocf",
        label_fullId: "reldocf_full"
    }, {
        labelId: "arf",
        value: "arf",
        tooltip: "t_id:arf",
        label_fullId: "arf_full"
    }, {
        labelId: "aldf",
        value: "aldf",
        tooltip: "t_id:aldf",
        label_fullId: "aldf_full"
    }],

    viewAsOptions: [{
        value: 1,
        labelId: "wl.simpleList",
        tooltip: "t_id:wl_a_simple_list"
    }, {
        value: 2,
        labelId: "wl.displayAs",
        tooltip: "t_id:wl_a_display_as"
    }]
}

export default Meta




