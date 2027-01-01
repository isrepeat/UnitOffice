#pragma once

namespace unitoffice::personaleventsbuilder::core::udk::pipeline {
    namespace details {
        template<class TNode>
        struct Inputs {};

        template<class TNode>
            requires requires { typename TNode::Inputs; }
        struct Inputs<TNode> : TNode::Inputs {};

        template<class TNode>
        struct Outputs {};

        template<class TNode>
            requires requires { typename TNode::Outputs; }
        struct Outputs<TNode> : TNode::Outputs {};

        template<class TNode>
        struct Operations {};

        template<class TNode>
            requires requires { typename TNode::Operations; }
        struct Operations<TNode> : TNode::Operations {};
    } // namespace details

    template<class TNode>
    struct Module : details::Inputs<TNode>, details::Outputs<TNode>, details::Operations<TNode> {};
}